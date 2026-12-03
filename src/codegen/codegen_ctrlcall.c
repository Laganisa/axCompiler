#include "../../include/codegen.h"

static int cmp_imm(
    uint8_t reg_n,
    uint32_t imm12,
    uint8_t sft)
{

    uint32_t ret = 0b11110001 << 24;

    ret |= (uint32_t)0b11111;
    ret |= ((uint32_t)reg_n << 5);
    ret |= ((uint32_t)imm12 << 10);
    ret |= ((uint32_t)sft << 22);

    return (int)ret;
}

static int cmp_reg(
    uint8_t reg_n,
    uint8_t reg_m,
    uint8_t imm6,
    uint8_t sft)
{

    uint32_t ret = 0b11101011 << 24;

    ret |= (uint32_t)0b11111;
    ret |= ((uint32_t)reg_n << 5);
    ret |= ((uint32_t)imm6 << 10);
    ret |= ((uint32_t)reg_m << 16);
    ret |= ((uint32_t)sft << 22);

    return (int)ret;
}

static int cmp_exreg(
    uint8_t reg_n,
    uint8_t reg_m,
    uint8_t imm3,
    uint8_t option)
{

    uint32_t ret = 0b11101011001 << 21;

    ret |= (uint32_t)0b11111;
    ret |= ((uint32_t)reg_n << 5);
    ret |= ((uint32_t)imm3 << 10);
    ret |= ((uint32_t)option << 13);
    ret |= ((uint32_t)reg_m << 16);

    return (int)ret;
}

static int cmn_imm(
    uint8_t reg_n,
    uint32_t imm12,
    uint8_t sft)
{

    uint32_t ret = 0b10110001 << 24;

    ret |= (uint32_t)0b11111;
    ret |= ((uint32_t)reg_n << 5);
    ret |= ((uint32_t)imm12 << 10);
    ret |= ((uint32_t)sft << 22);

    return (int)ret;
}

static int cmn_reg(
    uint8_t reg_n,
    uint8_t reg_m,
    uint8_t imm6,
    uint8_t sft)
{

    uint32_t ret = 0b10101011 << 24;

    ret |= (uint32_t)0b11111;
    ret |= ((uint32_t)reg_n << 5);
    ret |= ((uint32_t)imm6 << 10);
    ret |= ((uint32_t)reg_m << 16);
    ret |= ((uint32_t)sft << 22);

    return (int)ret;
}

static int cmn_exreg(
    uint8_t reg_n,
    uint8_t reg_m,
    uint8_t imm3,
    uint8_t option)
{

    uint32_t ret = 0b10101011001 << 21;

    ret |= (uint32_t)0b11111;
    ret |= ((uint32_t)reg_n << 5);
    ret |= ((uint32_t)imm3 << 10);
    ret |= ((uint32_t)option << 13);
    ret |= ((uint32_t)reg_m << 16);

    return (int)ret;
}

static int b_cond(
    uint8_t cond,
    uint32_t imm19)
{

    uint32_t ret = 0b01010100 << 24;

    ret |= (uint32_t)cond;
    ret |= ((uint32_t)imm19 << 5);

    return (int)ret;
}

static int b_func(
    uint32_t imm26)
{

    uint32_t ret = 0b000101 << 26;

    ret |= (uint32_t)imm26;

    return (int)ret;
}

static int bl_func(
    uint32_t imm26)
{

    uint32_t ret = 0b100101 << 26;

    ret |= (uint32_t)imm26;

    return (int)ret;
}

static int ret(
    uint8_t reg_n)
{

    uint32_t ret = 0b1101011001011111 << 16;

    ret |= ((uint32_t)reg_n << 5);

    return (int)ret;
}

static int csel(
    uint8_t reg_d,
    uint8_t reg_n,
    uint8_t reg_m,
    uint8_t cond)
{

    uint32_t ret = 0b10011010100 << 21;

    ret |= (uint32_t)reg_d;
    ret |= ((uint32_t)reg_n << 5);
    ret |= ((uint32_t)cond << 12);
    ret |= ((uint32_t)reg_m << 16);

    return (int)ret;
}

// todo: p473
static int cset(
    uint8_t reg_d,
    uint8_t cond)
{

    uint32_t ret = 0b10011010100 << 21;

    ret |= (uint32_t)reg_d;
    ret |= ((uint32_t)0b0111111 << 5);
    ret |= ((uint32_t)cond << 12);
    ret |= ((uint32_t)0b11111 << 16);

    return (int)ret;
}