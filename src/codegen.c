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

void codegen(ir *ir_arr)
{
    // 파일 입력 받은거
    // 생성하고 새로운 파일로 만들기
}