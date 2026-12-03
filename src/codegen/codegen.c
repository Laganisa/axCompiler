/*
    IR 명령을 AArch64 기계어로 바꿔 global_codegen_buffer에 쌓는다.
    레이블은 첫 순회에서 위치를 기록하고, 생성이 끝난 뒤 분기 오프셋을 보정한다.
*/
#include "codegen.h"

#define CODEGEN_PHYS_REG_COUNT 16

/*
    IR의 가상 레지스터와 변수를 실제 AArch64 레지스터에 연결한다.
    임시 레지스터는 마지막 사용 지점 이후 다시 free_reg_mask에 반환한다.
*/
typedef struct cg_loc
{
    uint64_t value;
    uint8_t type;
    uint8_t preg;
    uint8_t used;
} cg_loc;

/* IR 레이블 번호와 기계어 버퍼 안의 명령어 위치를 연결한다. */
typedef struct cg_lbl
{
    uint64_t id;
    uint32_t word_idx;
} cg_lbl;

/* 레이블 위치를 알기 전에 출력한 분기 명령의 패치 정보다. */
typedef struct cg_fix
{
    uint64_t lbl_id;
    uint32_t word_idx;
    uint8_t op;
} cg_fix;

/* 최종 기계어 버퍼. 각 항목은 AArch64 32비트 명령어 하나다. */
uint32_t global_codegen_buffer[MAX_CODEGEN_SIZE];
uint32_t global_codegen_count;

static cg_loc locs[CODEGEN_PHYS_REG_COUNT];
static cg_lbl lbls[MAX_IR_SIZE];
static cg_fix fixups[MAX_IR_SIZE];
static uint16_t last_use[MAX_IR_SIZE];
static uint32_t free_reg_mask;
static uint16_t lbl_cnt;
static uint16_t fix_cnt;
static uint8_t cg_err;

/* 사용 가능한 x0-x15 중 가장 낮은 번호의 레지스터를 빌린다. */
static int take_reg16(uint32_t *free_mask)
{
    if (free_mask == 0)
    {
        return -1;
    }

    uint32_t valid = *free_mask & 0x0000FFFFu;
    if (valid == 0)
    {
        return -1;
    }

    uint32_t lsb = valid & (uint32_t)(-(int32_t)valid);
    int reg = 31 - __builtin_clz(lsb);
    *free_mask &= ~(1u << reg);
    return reg;
}

/* 빌려 쓴 임시 물리 레지스터를 사용 가능 목록에 돌려준다. */
static void give_reg16(uint32_t *free_mask, int reg)
{
    if (free_mask != 0 && reg >= 0 && reg < CODEGEN_PHYS_REG_COUNT)
    {
        *free_mask |= 1u << reg;
    }
}

static void set_error(uint8_t error)
{
    if (cg_err == CODEGEN_OK)
    {
        cg_err = error;
    }
}

/* 버퍼 한도를 검사한 뒤 기계어 한 워드를 추가한다. */
static int emit_word(uint32_t word)
{
    if (global_codegen_count >= MAX_CODEGEN_SIZE)
    {
        set_error(CODEGEN_ERROR_BUFFER_FULL);
        return 0;
    }

    global_codegen_buffer[global_codegen_count++] = word;
    return 1;
}

static int find_label(uint64_t id)
{
    for (uint16_t i = 0; i < lbl_cnt; i++)
    {
        if (lbls[i].id == id)
        {
            return (int)i;
        }
    }
    return -1;
}

static int add_label(uint64_t id)
{
    if (find_label(id) >= 0 || lbl_cnt >= MAX_IR_SIZE)
    {
        set_error(CODEGEN_ERROR_INVALID_LABEL);
        return 0;
    }

    lbls[lbl_cnt].id = id;
    lbls[lbl_cnt].word_idx = global_codegen_count;
    lbl_cnt++;
    return 1;
}

/* 분기 목표는 뒤에서 패치하므로 우선 오프셋 0으로 명령을 예약한다. */
static int emit_branch(uint8_t op, uint64_t lbl_id)
{
    if (fix_cnt >= MAX_IR_SIZE)
    {
        set_error(CODEGEN_ERROR_INVALID_LABEL);
        return 0;
    }

    uint32_t ins = op == IR_JMP ? 0x14000000u : 0x54000000u;
    if (!emit_word(ins))
    {
        return 0;
    }

    fixups[fix_cnt].lbl_id = lbl_id;
    fixups[fix_cnt].word_idx = global_codegen_count - 1;
    fixups[fix_cnt].op = op;
    fix_cnt++;
    return 1;
}

/* 모든 레이블을 찾은 뒤 AArch64 PC-relative 분기 오프셋을 기록한다. */
static int patch_branches(void)
{
    for (uint16_t i = 0; i < fix_cnt; i++)
    {
        int lbl_idx = find_label(fixups[i].lbl_id);
        if (lbl_idx < 0)
        {
            set_error(CODEGEN_ERROR_INVALID_LABEL);
            return 0;
        }

        int64_t offset =
            (int64_t)lbls[lbl_idx].word_idx -
            (int64_t)fixups[i].word_idx;
        uint32_t ins;

        if (fixups[i].op == IR_JMP)
        {
            if (offset < -0x2000000LL || offset > 0x1FFFFFFLL)
            {
                set_error(CODEGEN_ERROR_INVALID_LABEL);
                return 0;
            }

            ins = 0x14000000u |
                  ((uint32_t)((uint64_t)offset & 0x03FFFFFFu));
        }
        else
        {
            if (offset < -0x40000LL || offset > 0x3FFFFLL)
            {
                set_error(CODEGEN_ERROR_INVALID_LABEL);
                return 0;
            }

            uint32_t cond;
            switch (fixups[i].op)
            {
            case IR_JE:
                cond = 0;
                break;
            case IR_JNE:
                cond = 1;
                break;
            case IR_JL:
                cond = 11;
                break;
            case IR_JG:
                cond = 12;
                break;
            default:
                set_error(CODEGEN_ERROR_INVALID_LABEL);
                return 0;
            }

            ins = 0x54000000u |
                  (((uint32_t)((uint64_t)offset & 0x7FFFFu)) << 5) |
                  cond;
        }

        global_codegen_buffer[fixups[i].word_idx] = ins;
    }
    return 1;
}

static int find_location(reg_op opnd)
{
    if (opnd.type != IR_REG_TYPE && opnd.type != IR_VAR_TYPE)
    {
        return -1;
    }

    for (uint8_t i = 0; i < CODEGEN_PHYS_REG_COUNT; i++)
    {
        if (locs[i].used &&
            locs[i].type == opnd.type &&
            locs[i].value == opnd.value)
        {
            return locs[i].preg;
        }
    }
    return -1;
}

static int get_location(reg_op opnd, uint8_t create)
{
    int preg = find_location(opnd);
    if (preg >= 0)
    {
        return preg;
    }

    if (!create ||
        (opnd.type != IR_REG_TYPE && opnd.type != IR_VAR_TYPE) ||
        (opnd.type == IR_REG_TYPE && opnd.value >= MAX_IR_SIZE))
    {
        set_error(CODEGEN_ERROR_INVALID_OPERAND);
        return -1;
    }

    preg = take_reg16(&free_reg_mask);
    if (preg < 0)
    {
        set_error(CODEGEN_ERROR_REGISTER_EXHAUSTED);
        return -1;
    }

    locs[preg].value = opnd.value;
    locs[preg].type = opnd.type;
    locs[preg].preg = (uint8_t)preg;
    locs[preg].used = 1;
    return preg;
}

/* 64비트 상수는 MOVZ로 시작하고 나머지 16비트 조각을 MOVK로 채운다. */
static int emit_immediate(uint8_t reg, uint64_t value)
{
    int first_hw = 0;
    while (first_hw < 4 &&
           ((value >> (first_hw * 16)) & 0xFFFFu) == 0)
    {
        first_hw++;
    }

    if (first_hw == 4)
    {
        return emit_word(0xD2800000u | reg);
    }

    uint32_t imm16 =
        (uint32_t)((value >> (first_hw * 16)) & 0xFFFFu);
    if (!emit_word(
            0xD2800000u |
            ((uint32_t)first_hw << 21) |
            (imm16 << 5) |
            reg))
    {
        return 0;
    }

    for (int hw = first_hw + 1; hw < 4; hw++)
    {
        imm16 = (uint32_t)((value >> (hw * 16)) & 0xFFFFu);
        if (imm16 != 0 &&
            !emit_word(
                0xF2800000u |
                ((uint32_t)hw << 21) |
                (imm16 << 5) |
                reg))
        {
            return 0;
        }
    }
    return 1;
}

static int operand_register(reg_op opnd, int *is_tmp)
{
    *is_tmp = 0;

    if (opnd.type == IR_REG_TYPE || opnd.type == IR_VAR_TYPE)
    {
        return get_location(opnd, 0);
    }
    if (opnd.type != IR_IMM_TYPE)
    {
        set_error(CODEGEN_ERROR_INVALID_OPERAND);
        return -1;
    }

    int preg = take_reg16(&free_reg_mask);
    if (preg < 0)
    {
        set_error(CODEGEN_ERROR_REGISTER_EXHAUSTED);
        return -1;
    }

    *is_tmp = 1;
    if (!emit_immediate((uint8_t)preg, opnd.value))
    {
        give_reg16(&free_reg_mask, preg);
        *is_tmp = 0;
        return -1;
    }
    return preg;
}

static void release_scratch(int preg, int is_tmp)
{
    if (is_tmp)
    {
        give_reg16(&free_reg_mask, preg);
    }
}

/* 마지막 사용이 끝난 IR 임시 레지스터의 물리 레지스터를 회수한다. */
static void release_dead_temporaries(uint16_t ir_idx)
{
    for (uint8_t i = 0; i < CODEGEN_PHYS_REG_COUNT; i++)
    {
        if (locs[i].used &&
            locs[i].type == IR_REG_TYPE &&
            locs[i].value < MAX_IR_SIZE &&
            last_use[locs[i].value] == ir_idx)
        {
            give_reg16(&free_reg_mask, locs[i].preg);
            locs[i].used = 0;
        }
    }
}

static int nop(void)
{
    uint32_t ins = 0xD503201Fu;
    return (int)ins;
}

/* 각 가상 임시 레지스터의 마지막 사용 IR 위치를 미리 계산한다. */
static void analyze_register_lifetimes(ir *ir_arr, uint16_t ir_cnt)
{
    for (uint16_t i = 0; i < MAX_IR_SIZE; i++)
    {
        last_use[i] = 0;
    }

    for (uint16_t i = 0; i < ir_cnt; i++)
    {
        if (ir_arr[i].dst.type == IR_REG_TYPE &&
            ir_arr[i].dst.value < MAX_IR_SIZE)
        {
            last_use[ir_arr[i].dst.value] = i;
        }
    }

    for (uint16_t i = 0; i < ir_cnt; i++)
    {
        if (ir_arr[i].src1.type == IR_REG_TYPE &&
            ir_arr[i].src1.value < MAX_IR_SIZE)
        {
            last_use[ir_arr[i].src1.value] = i;
        }
        if (ir_arr[i].src2.type == IR_REG_TYPE &&
            ir_arr[i].src2.value < MAX_IR_SIZE)
        {
            last_use[ir_arr[i].src2.value] = i;
        }
    }
}

/* IR_MOV의 즉시값은 상수 로드, 레지스터 값은 ORR 별칭 MOV로 변환한다. */
static int emit_move(reg_op dst, reg_op src)
{
    int dst_preg = get_location(dst, 1);
    if (dst_preg < 0)
    {
        return 0;
    }

    if (src.type == IR_IMM_TYPE)
    {
        return emit_immediate((uint8_t)dst_preg, src.value);
    }

    int src_preg = get_location(src, 0);
    if (src_preg < 0)
    {
        return 0;
    }
    if (dst_preg == src_preg)
    {
        return 1;
    }

    return emit_word(
        0xAA0003E0u |
        ((uint32_t)src_preg << 16) |
        (uint32_t)dst_preg);
}

/* 두 피연산자의 형태에 따라 산술·비트 연산 명령을 생성한다. */
static int emit_binary(ir *ins)
{
    int dst_preg = get_location(ins->dst, 1);
    if (dst_preg < 0)
    {
        return 0;
    }

    int src1_tmp = 0;
    int src1_preg = operand_register(ins->src1, &src1_tmp);
    if (src1_preg < 0)
    {
        return 0;
    }

    uint32_t ins_word;
    int src2_tmp = 0;
    int src2_preg = -1;

    if ((ins->op == IR_ADD || ins->op == IR_SUB) &&
        ins->src2.type == IR_IMM_TYPE)
    {
        if (codegen_add_sub(
                ins->op,
                (uint8_t)dst_preg,
                (uint8_t)src1_preg,
                ins->src2.value,
                CODEGEN_OPERAND_IMM,
                &ins_word))
        {
            if (!emit_word(ins_word))
            {
                release_scratch(src1_preg, src1_tmp);
                return 0;
            }
            release_scratch(src1_preg, src1_tmp);
            return 1;
        }
    }

    src2_preg = operand_register(ins->src2, &src2_tmp);
    if (src2_preg < 0)
    {
        release_scratch(src1_preg, src1_tmp);
        return 0;
    }

    switch (ins->op)
    {
    case IR_ADD:
    case IR_SUB:
        if (!codegen_add_sub(
                ins->op,
                (uint8_t)dst_preg,
                (uint8_t)src1_preg,
                (uint64_t)src2_preg,
                CODEGEN_OPERAND_REG,
                &ins_word))
        {
            set_error(CODEGEN_ERROR_INVALID_OPERAND);
            break;
        }
        break;
    case IR_MUL:
        ins_word = 0x9B007C00u |
                   ((uint32_t)src2_preg << 16) |
                   ((uint32_t)src1_preg << 5) |
                   (uint32_t)dst_preg;
        break;
    case IR_DIV:
        ins_word = 0x9AC00C00u |
                   ((uint32_t)src2_preg << 16) |
                   ((uint32_t)src1_preg << 5) |
                   (uint32_t)dst_preg;
        break;
    case IR_AND:
        ins_word = 0x8A000000u |
                   ((uint32_t)src2_preg << 16) |
                   ((uint32_t)src1_preg << 5) |
                   (uint32_t)dst_preg;
        break;
    case IR_OR:
        ins_word = 0xAA000000u |
                   ((uint32_t)src2_preg << 16) |
                   ((uint32_t)src1_preg << 5) |
                   (uint32_t)dst_preg;
        break;
    case IR_XOR:
        ins_word = 0xCA000000u |
                   ((uint32_t)src2_preg << 16) |
                   ((uint32_t)src1_preg << 5) |
                   (uint32_t)dst_preg;
        break;
    default:
        set_error(CODEGEN_ERROR_UNSUPPORTED_IR);
        break;
    }

    int ok = cg_err == CODEGEN_OK && emit_word(ins_word);
    release_scratch(src1_preg, src1_tmp);
    release_scratch(src2_preg, src2_tmp);
    return ok;
}

/* CMP 즉시값 범위를 벗어나면 상수를 레지스터에 적재해 비교한다. */
static int emit_compare(ir *ins)
{
    int src1_tmp = 0;
    int src1_preg = operand_register(ins->src1, &src1_tmp);
    if (src1_preg < 0)
    {
        return 0;
    }

    uint32_t ins_word;
    if (ins->src2.type == IR_IMM_TYPE)
    {
        uint64_t imm = ins->src2.value;
        uint8_t shift = 0;
        if (imm > 0xFFFu)
        {
            if ((imm & 0xFFFu) != 0 ||
                (imm >> 12) > 0xFFFu)
            {
                int src2_tmp = 0;
                int src2_preg =
                    operand_register(ins->src2, &src2_tmp);
                if (src2_preg < 0)
                {
                    release_scratch(src1_preg, src1_tmp);
                    return 0;
                }

                ins_word = 0xEB00001Fu |
                           ((uint32_t)src2_preg << 16) |
                           ((uint32_t)src1_preg << 5);
                int ok = emit_word(ins_word);
                release_scratch(src1_preg, src1_tmp);
                release_scratch(src2_preg, src2_tmp);
                return ok;
            }
            imm >>= 12;
            shift = 1;
        }

        ins_word = 0xF100001Fu |
                   ((uint32_t)imm << 10) |
                   ((uint32_t)shift << 22) |
                   ((uint32_t)src1_preg << 5);
    }
    else
    {
        int src2_tmp = 0;
        int src2_preg = operand_register(ins->src2, &src2_tmp);
        if (src2_preg < 0)
        {
            release_scratch(src1_preg, src1_tmp);
            return 0;
        }

        ins_word = 0xEB00001Fu |
                   ((uint32_t)src2_preg << 16) |
                   ((uint32_t)src1_preg << 5);
        int ok = emit_word(ins_word);
        release_scratch(src1_preg, src1_tmp);
        release_scratch(src2_preg, src2_tmp);
        return ok;
    }

    int ok = emit_word(ins_word);
    release_scratch(src1_preg, src1_tmp);
    return ok;
}

/* 반환값을 x0에 두고 프로세스 종료 syscall을 실행한다. */
static int emit_return(reg_op src)
{
    if (src.type != IR_NULL_TYPE)
    {
        if (src.type == IR_IMM_TYPE)
        {
            if (!emit_immediate(0, src.value))
            {
                return 0;
            }
        }
        else
        {
            int src_preg = get_location(src, 0);
            if (src_preg < 0)
            {
                return 0;
            }
            if (src_preg != 0 &&
                !emit_word(
                    0xAA0003E0u |
                    ((uint32_t)src_preg << 16)))
            {
                return 0;
            }
        }
    }

    uint32_t set_exit_syscall =
        0xD2800000u |
        ((uint32_t)axLIB_SYS_EXIT << 5) |
        8u;
    return emit_word(set_exit_syscall) &&
           emit_word(0xD4000001u) &&
           emit_word(0x14000000u);
}

/* IR opcode에 알맞은 명령어 생성 함수로 전달한다. */
static int emit_ir(ir *ins)
{
    switch (ins->op)
    {
    case IR_NOP:
        return emit_word((uint32_t)nop());
    case IR_MOV:
        return emit_move(ins->dst, ins->src1);
    case IR_ADD:
    case IR_SUB:
    case IR_MUL:
    case IR_DIV:
    case IR_AND:
    case IR_OR:
    case IR_XOR:
        return emit_binary(ins);
    case IR_CMP:
        return emit_compare(ins);
    case IR_LABEL:
        if (ins->dst.type != IR_LABEL_TYPE)
        {
            set_error(CODEGEN_ERROR_INVALID_LABEL);
            return 0;
        }
        return add_label(ins->dst.value);
    case IR_JMP:
    case IR_JE:
    case IR_JNE:
    case IR_JL:
    case IR_JG:
        if (ins->dst.type != IR_LABEL_TYPE)
        {
            set_error(CODEGEN_ERROR_INVALID_LABEL);
            return 0;
        }
        return emit_branch(ins->op, ins->dst.value);
    case IR_RET:
        return emit_return(ins->src1);
    case IR_LOAD:
    case IR_STORE:
    case IR_CALL:
    default:
        set_error(CODEGEN_ERROR_UNSUPPORTED_IR);
        return 0;
    }
}

check_Gen codegen(ir *ir_arr, char *out_name)
{
    check_Gen gen = {0};
    (void)out_name;

    /* 매번 새 IR 입력을 생성하므로 출력 버퍼와 임시 상태를 초기화한다. */
    global_codegen_count = 0;
    lbl_cnt = 0;
    fix_cnt = 0;
    free_reg_mask = 0x0000FFFFu;
    cg_err = CODEGEN_OK;

    for (uint8_t i = 0; i < CODEGEN_PHYS_REG_COUNT; i++)
    {
        locs[i] = (cg_loc){0};
    }

    if (ir_arr == 0 || global_ir_count > MAX_IR_SIZE)
    {
        gen.error_code = CODEGEN_ERROR_INVALID_INPUT;
        return gen;
    }

    analyze_register_lifetimes(ir_arr, global_ir_count);

    for (uint16_t i = 0; i < global_ir_count; i++)
    {
        gen.pos = i;
        if (!emit_ir(&ir_arr[i]))
        {
            gen.error_code = cg_err;
            gen.node_pos = (uint16_t)global_codegen_count;
            return gen;
        }

        if (ir_arr[i].op == IR_RET)
        {
            gen.gen_is_end = 1;
        }
        release_dead_temporaries(i);
    }

    if (!patch_branches())
    {
        gen.error_code = cg_err;
        gen.node_pos = (uint16_t)global_codegen_count;
        return gen;
    }

    gen.error_code = CODEGEN_OK;
    gen.node_pos = (uint16_t)global_codegen_count;
    return gen;
}