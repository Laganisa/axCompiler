#include "codegen.h"

/*
    여기서 해야하는 일은
    ir에서 나온 레지스터에 이름을 붙여주는 것이랑
    뭐 등등을 하기
*/

static int take_reg16(uint32_t *free_mask)
{
    if (!free_mask)
    {
        return -1;
    }

    uint32_t valid = (*free_mask) & 0x1FFFFFFFu & 0x0000FFFFu;
    if (valid == 0u)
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
    if (!free_mask)
    {
        return;
    }

    if (reg >= 0 && reg <= 15 && ((0x1FFFFFFFu >> reg) & 1u))
    {
        *free_mask |= (1u << reg);
    }
}

check_Gen codegen(ir *ir_arr, char *compil_file_name)
{
    check_Gen new_gen = {0};

    // 파일 입력 받은거
    // 생성하고 새로운 파일로 만들기

    // 새로운 파일 만들기

    // 배열 순회하면서 ir을 읽은걸 기계어로 변환하기
    int i = 0;

    while (1)
    {
        switch (ir_arr[i].op)
        {
        case IR_NOP:

            break;

        default:
            break;
        }

        i++;
    }

    return new_gen;
}