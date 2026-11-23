#include "codegen.h"

#define CODEGEN_PHYS_REG_COUNT 16

typedef struct codegen_location
{
    uint64_t value;
    uint8_t type;
    uint8_t physical_reg;
    uint8_t is_used;
} codegen_location;

typedef struct codegen_label
{
    uint64_t id;
    uint32_t word_index;
} codegen_label;

typedef struct codegen_fixup
{
    uint64_t label_id;
    uint32_t word_index;
    uint8_t op;
} codegen_fixup;

uint32_t global_codegen_buffer[MAX_CODEGEN_SIZE];
uint32_t global_codegen_count;

static codegen_location locations[CODEGEN_PHYS_REG_COUNT];
static codegen_label labels[MAX_IR_SIZE];
static codegen_fixup fixups[MAX_IR_SIZE];
static uint16_t last_reg_use[MAX_IR_SIZE];
static uint32_t free_register_mask;
static uint16_t label_count;
static uint16_t fixup_count;
static uint8_t codegen_error;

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

static void give_reg16(uint32_t *free_mask, int reg)
{
    if (free_mask != 0 && reg >= 0 && reg < CODEGEN_PHYS_REG_COUNT)
    {
        *free_mask |= 1u << reg;
    }
}

static void set_error(uint8_t error)
{
    if (codegen_error == CODEGEN_OK)
    {
        codegen_error = error;
    }
}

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
    for (uint16_t i = 0; i < label_count; i++)
    {
        if (labels[i].id == id)
        {
            return (int)i;
        }
    }
    return -1;
}

static int add_label(uint64_t id)
{
    if (find_label(id) >= 0 || label_count >= MAX_IR_SIZE)
    {
        set_error(CODEGEN_ERROR_INVALID_LABEL);
        return 0;
    }

    labels[label_count].id = id;
    labels[label_count].word_index = global_codegen_count;
    label_count++;
    return 1;
}

static int emit_branch(uint8_t op, uint64_t label_id)
{
    if (fixup_count >= MAX_IR_SIZE)
    {
        set_error(CODEGEN_ERROR_INVALID_LABEL);
        return 0;
    }

    uint32_t instruction = op == IR_JMP ? 0x14000000u : 0x54000000u;
    if (!emit_word(instruction))
    {
        return 0;
    }

    fixups[fixup_count].label_id = label_id;
    fixups[fixup_count].word_index = global_codegen_count - 1;
    fixups[fixup_count].op = op;
    fixup_count++;
    return 1;
}

static int patch_branches(void)
{
    for (uint16_t i = 0; i < fixup_count; i++)
    {
        int label_index = find_label(fixups[i].label_id);
        if (label_index < 0)
        {
            set_error(CODEGEN_ERROR_INVALID_LABEL);
            return 0;
        }

        int64_t offset =
            (int64_t)labels[label_index].word_index -
            (int64_t)fixups[i].word_index;
        uint32_t instruction;

        if (fixups[i].op == IR_JMP)
        {
            if (offset < -0x2000000LL || offset > 0x1FFFFFFLL)
            {
                set_error(CODEGEN_ERROR_INVALID_LABEL);
                return 0;
            }

            instruction = 0x14000000u |
                          ((uint32_t)((uint64_t)offset & 0x03FFFFFFu));
        }
        else
        {
            if (offset < -0x40000LL || offset > 0x3FFFFLL)
            {
                set_error(CODEGEN_ERROR_INVALID_LABEL);
                return 0;
            }

            uint32_t condition;
            switch (fixups[i].op)
            {
            case IR_JE:
                condition = 0;
                break;
            case IR_JNE:
                condition = 1;
                break;
            case IR_JL:
                condition = 11;
                break;
            case IR_JG:
                condition = 12;
                break;
            default:
                set_error(CODEGEN_ERROR_INVALID_LABEL);
                return 0;
            }

            instruction = 0x54000000u |
                          (((uint32_t)((uint64_t)offset & 0x7FFFFu)) << 5) |
                          condition;
        }

        global_codegen_buffer[fixups[i].word_index] = instruction;
    }
    return 1;
}

static int find_location(reg_op operand)
{
    if (operand.type != IR_REG_TYPE && operand.type != IR_VAR_TYPE)
    {
        return -1;
    }

    for (uint8_t i = 0; i < CODEGEN_PHYS_REG_COUNT; i++)
    {
        if (locations[i].is_used &&
            locations[i].type == operand.type &&
            locations[i].value == operand.value)
        {
            return locations[i].physical_reg;
        }
    }
    return -1;
}

static int get_location(reg_op operand, uint8_t create)
{
    int physical_reg = find_location(operand);
    if (physical_reg >= 0)
    {
        return physical_reg;
    }

    if (!create ||
        (operand.type != IR_REG_TYPE && operand.type != IR_VAR_TYPE) ||
        (operand.type == IR_REG_TYPE && operand.value >= MAX_IR_SIZE))
    {
        set_error(CODEGEN_ERROR_INVALID_OPERAND);
        return -1;
    }

    physical_reg = take_reg16(&free_register_mask);
    if (physical_reg < 0)
    {
        set_error(CODEGEN_ERROR_REGISTER_EXHAUSTED);
        return -1;
    }

    locations[physical_reg].value = operand.value;
    locations[physical_reg].type = operand.type;
    locations[physical_reg].physical_reg = (uint8_t)physical_reg;
    locations[physical_reg].is_used = 1;
    return physical_reg;
}

static int emit_immediate(uint8_t reg, uint64_t value)
{
    int first_halfword = 0;
    while (first_halfword < 4 &&
           ((value >> (first_halfword * 16)) & 0xFFFFu) == 0)
    {
        first_halfword++;
    }

    if (first_halfword == 4)
    {
        return emit_word(0xD2800000u | reg);
    }

    uint32_t imm16 =
        (uint32_t)((value >> (first_halfword * 16)) & 0xFFFFu);
    if (!emit_word(
            0xD2800000u |
            ((uint32_t)first_halfword << 21) |
            (imm16 << 5) |
            reg))
    {
        return 0;
    }

    for (int halfword = first_halfword + 1; halfword < 4; halfword++)
    {
        imm16 = (uint32_t)((value >> (halfword * 16)) & 0xFFFFu);
        if (imm16 != 0 &&
            !emit_word(
                0xF2800000u |
                ((uint32_t)halfword << 21) |
                (imm16 << 5) |
                reg))
        {
            return 0;
        }
    }
    return 1;
}

static int operand_register(reg_op operand, int *is_scratch)
{
    *is_scratch = 0;

    if (operand.type == IR_REG_TYPE || operand.type == IR_VAR_TYPE)
    {
        return get_location(operand, 0);
    }
    if (operand.type != IR_IMM_TYPE)
    {
        set_error(CODEGEN_ERROR_INVALID_OPERAND);
        return -1;
    }

    int physical_reg = take_reg16(&free_register_mask);
    if (physical_reg < 0)
    {
        set_error(CODEGEN_ERROR_REGISTER_EXHAUSTED);
        return -1;
    }

    *is_scratch = 1;
    if (!emit_immediate((uint8_t)physical_reg, operand.value))
    {
        give_reg16(&free_register_mask, physical_reg);
        *is_scratch = 0;
        return -1;
    }
    return physical_reg;
}

static void release_scratch(int physical_reg, int is_scratch)
{
    if (is_scratch)
    {
        give_reg16(&free_register_mask, physical_reg);
    }
}

static void release_dead_temporaries(uint16_t ir_pos)
{
    for (uint8_t i = 0; i < CODEGEN_PHYS_REG_COUNT; i++)
    {
        if (locations[i].is_used &&
            locations[i].type == IR_REG_TYPE &&
            locations[i].value < MAX_IR_SIZE &&
            last_reg_use[locations[i].value] == ir_pos)
        {
            give_reg16(&free_register_mask, locations[i].physical_reg);
            locations[i].is_used = 0;
        }
    }
}

static int nop(void)
{
    uint32_t instruction = 0xD503201Fu;
    return (int)instruction;
}

static void analyze_register_lifetimes(ir *ir_arr, uint16_t ir_count)
{
    for (uint16_t i = 0; i < MAX_IR_SIZE; i++)
    {
        last_reg_use[i] = 0;
    }

    for (uint16_t i = 0; i < ir_count; i++)
    {
        if (ir_arr[i].dst.type == IR_REG_TYPE &&
            ir_arr[i].dst.value < MAX_IR_SIZE)
        {
            last_reg_use[ir_arr[i].dst.value] = i;
        }
    }

    for (uint16_t i = 0; i < ir_count; i++)
    {
        if (ir_arr[i].src1.type == IR_REG_TYPE &&
            ir_arr[i].src1.value < MAX_IR_SIZE)
        {
            last_reg_use[ir_arr[i].src1.value] = i;
        }
        if (ir_arr[i].src2.type == IR_REG_TYPE &&
            ir_arr[i].src2.value < MAX_IR_SIZE)
        {
            last_reg_use[ir_arr[i].src2.value] = i;
        }
    }
}

static int emit_move(reg_op dst, reg_op src)
{
    int dst_reg = get_location(dst, 1);
    if (dst_reg < 0)
    {
        return 0;
    }

    if (src.type == IR_IMM_TYPE)
    {
        return emit_immediate((uint8_t)dst_reg, src.value);
    }

    int src_reg = get_location(src, 0);
    if (src_reg < 0)
    {
        return 0;
    }
    if (dst_reg == src_reg)
    {
        return 1;
    }

    return emit_word(
        0xAA0003E0u |
        ((uint32_t)src_reg << 16) |
        (uint32_t)dst_reg);
}

static int emit_binary(ir *instruction)
{
    int dst_reg = get_location(instruction->dst, 1);
    if (dst_reg < 0)
    {
        return 0;
    }

    int src1_scratch = 0;
    int src1_reg = operand_register(instruction->src1, &src1_scratch);
    if (src1_reg < 0)
    {
        return 0;
    }

    uint32_t word;
    int src2_scratch = 0;
    int src2_reg = -1;

    if ((instruction->op == IR_ADD || instruction->op == IR_SUB) &&
        instruction->src2.type == IR_IMM_TYPE)
    {
        if (codegen_add_sub(
                instruction->op,
                (uint8_t)dst_reg,
                (uint8_t)src1_reg,
                instruction->src2.value,
                CODEGEN_OPERAND_IMM,
                &word))
        {
            if (!emit_word(word))
            {
                release_scratch(src1_reg, src1_scratch);
                return 0;
            }
            release_scratch(src1_reg, src1_scratch);
            return 1;
        }
    }

    src2_reg = operand_register(instruction->src2, &src2_scratch);
    if (src2_reg < 0)
    {
        release_scratch(src1_reg, src1_scratch);
        return 0;
    }

    switch (instruction->op)
    {
    case IR_ADD:
    case IR_SUB:
        if (!codegen_add_sub(
                instruction->op,
                (uint8_t)dst_reg,
                (uint8_t)src1_reg,
                (uint64_t)src2_reg,
                CODEGEN_OPERAND_REG,
                &word))
        {
            set_error(CODEGEN_ERROR_INVALID_OPERAND);
            break;
        }
        break;
    case IR_MUL:
        word = 0x9B007C00u |
               ((uint32_t)src2_reg << 16) |
               ((uint32_t)src1_reg << 5) |
               (uint32_t)dst_reg;
        break;
    case IR_DIV:
        word = 0x9AC00C00u |
               ((uint32_t)src2_reg << 16) |
               ((uint32_t)src1_reg << 5) |
               (uint32_t)dst_reg;
        break;
    case IR_AND:
        word = 0x8A000000u |
               ((uint32_t)src2_reg << 16) |
               ((uint32_t)src1_reg << 5) |
               (uint32_t)dst_reg;
        break;
    case IR_OR:
        word = 0xAA000000u |
               ((uint32_t)src2_reg << 16) |
               ((uint32_t)src1_reg << 5) |
               (uint32_t)dst_reg;
        break;
    case IR_XOR:
        word = 0xCA000000u |
               ((uint32_t)src2_reg << 16) |
               ((uint32_t)src1_reg << 5) |
               (uint32_t)dst_reg;
        break;
    default:
        set_error(CODEGEN_ERROR_UNSUPPORTED_IR);
        break;
    }

    int emitted = codegen_error == CODEGEN_OK && emit_word(word);
    release_scratch(src1_reg, src1_scratch);
    release_scratch(src2_reg, src2_scratch);
    return emitted;
}

static int emit_compare(ir *instruction)
{
    int src1_scratch = 0;
    int src1_reg = operand_register(instruction->src1, &src1_scratch);
    if (src1_reg < 0)
    {
        return 0;
    }

    uint32_t word;
    if (instruction->src2.type == IR_IMM_TYPE)
    {
        uint64_t immediate = instruction->src2.value;
        uint8_t shift = 0;
        if (immediate > 0xFFFu)
        {
            if ((immediate & 0xFFFu) != 0 ||
                (immediate >> 12) > 0xFFFu)
            {
                int src2_scratch = 0;
                int src2_reg =
                    operand_register(instruction->src2, &src2_scratch);
                if (src2_reg < 0)
                {
                    release_scratch(src1_reg, src1_scratch);
                    return 0;
                }

                word = 0xEB00001Fu |
                       ((uint32_t)src2_reg << 16) |
                       ((uint32_t)src1_reg << 5);
                int emitted = emit_word(word);
                release_scratch(src1_reg, src1_scratch);
                release_scratch(src2_reg, src2_scratch);
                return emitted;
            }
            immediate >>= 12;
            shift = 1;
        }

        word = 0xF100001Fu |
               ((uint32_t)immediate << 10) |
               ((uint32_t)shift << 22) |
               ((uint32_t)src1_reg << 5);
    }
    else
    {
        int src2_scratch = 0;
        int src2_reg = operand_register(instruction->src2, &src2_scratch);
        if (src2_reg < 0)
        {
            release_scratch(src1_reg, src1_scratch);
            return 0;
        }

        word = 0xEB00001Fu |
               ((uint32_t)src2_reg << 16) |
               ((uint32_t)src1_reg << 5);
        int emitted = emit_word(word);
        release_scratch(src1_reg, src1_scratch);
        release_scratch(src2_reg, src2_scratch);
        return emitted;
    }

    int emitted = emit_word(word);
    release_scratch(src1_reg, src1_scratch);
    return emitted;
}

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
            int src_reg = get_location(src, 0);
            if (src_reg < 0)
            {
                return 0;
            }
            if (src_reg != 0 &&
                !emit_word(
                    0xAA0003E0u |
                    ((uint32_t)src_reg << 16)))
            {
                return 0;
            }
        }
    }
    return emit_word(0xD65F03C0u);
}

static int emit_ir(ir *instruction)
{
    switch (instruction->op)
    {
    case IR_NOP:
        return emit_word((uint32_t)nop());
    case IR_MOV:
        return emit_move(instruction->dst, instruction->src1);
    case IR_ADD:
    case IR_SUB:
    case IR_MUL:
    case IR_DIV:
    case IR_AND:
    case IR_OR:
    case IR_XOR:
        return emit_binary(instruction);
    case IR_CMP:
        return emit_compare(instruction);
    case IR_LABEL:
        if (instruction->dst.type != IR_LABEL_TYPE)
        {
            set_error(CODEGEN_ERROR_INVALID_LABEL);
            return 0;
        }
        return add_label(instruction->dst.value);
    case IR_JMP:
    case IR_JE:
    case IR_JNE:
    case IR_JL:
    case IR_JG:
        if (instruction->dst.type != IR_LABEL_TYPE)
        {
            set_error(CODEGEN_ERROR_INVALID_LABEL);
            return 0;
        }
        return emit_branch(instruction->op, instruction->dst.value);
    case IR_RET:
        return emit_return(instruction->src1);
    case IR_LOAD:
    case IR_STORE:
    case IR_CALL:
    default:
        set_error(CODEGEN_ERROR_UNSUPPORTED_IR);
        return 0;
    }
}

check_Gen codegen(ir *ir_arr, char *compil_file_name)
{
    check_Gen result = {0};
    (void)compil_file_name;

    global_codegen_count = 0;
    label_count = 0;
    fixup_count = 0;
    free_register_mask = 0x0000FFFFu;
    codegen_error = CODEGEN_OK;

    for (uint8_t i = 0; i < CODEGEN_PHYS_REG_COUNT; i++)
    {
        locations[i] = (codegen_location){0};
    }

    if (ir_arr == 0 || global_ir_count > MAX_IR_SIZE)
    {
        result.error_code = CODEGEN_ERROR_INVALID_INPUT;
        return result;
    }

    analyze_register_lifetimes(ir_arr, global_ir_count);

    for (uint16_t i = 0; i < global_ir_count; i++)
    {
        result.pos = i;
        if (!emit_ir(&ir_arr[i]))
        {
            result.error_code = codegen_error;
            result.node_pos = (uint16_t)global_codegen_count;
            return result;
        }

        if (ir_arr[i].op == IR_RET)
        {
            result.gen_is_end = 1;
        }
        release_dead_temporaries(i);
    }

    if (!patch_branches())
    {
        result.error_code = codegen_error;
        result.node_pos = (uint16_t)global_codegen_count;
        return result;
    }

    result.error_code = CODEGEN_OK;
    result.node_pos = (uint16_t)global_codegen_count;
    return result;
}