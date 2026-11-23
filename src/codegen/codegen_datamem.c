#include "../../include/codegen.h"

// todo p531
static int ldr_imm(
    uint8_t reg_d,
    uint32_t imm16,
    uint8_t hw)
{

    uint32_t ret = 0b110100101 << 23;

    ret |= (uint32_t)reg_d;
    ret |= ((uint32_t)imm16 << 5);
    ret |= ((uint32_t)hw << 21);

    return (int)ret;
}

static int ldr_literal(
    uint8_t reg_t,
    uint32_t imm19)
{

    uint32_t ret = 0b01011 << 27;

    ret |= (uint32_t)reg_t;
    ret |= ((uint32_t)imm19 << 5);

    return (int)ret;
}

static int ldr_reg(
    uint8_t reg_t,
    uint32_t reg_n,
    uint8_t S,
    uint8_t option,
    uint8_t reg_m)
{

    uint32_t ret = 0b11111000011 << 21;

    ret |= (uint32_t)reg_t;
    ret |= ((uint32_t)reg_n << 16);
    ret |= ((uint32_t)0b10 << 10);
    ret |= ((uint32_t)S << 12);
    ret |= ((uint32_t)option << 13);
    ret |= ((uint32_t)reg_m << 16);

    return (int)ret;
}

static int str_imm(
    uint8_t reg_t,
    uint8_t reg_n,
    uint32_t imm9)
{

    uint32_t ret = 0b11111000000 << 21;

    ret |= (uint32_t)reg_t;
    ret |= ((uint32_t)reg_n << 5);
    ret |= ((uint32_t)0b01 << 10);
    ret |= ((uint32_t)imm9 << 12);

    return (int)ret;
}

static int str_reg(
    uint8_t reg_t,
    uint32_t reg_n,
    uint8_t S,
    uint8_t option,
    uint8_t reg_m)
{

    uint32_t ret = 0b11111000001 << 21;

    ret |= (uint32_t)reg_t;
    ret |= ((uint32_t)reg_n << 16);
    ret |= ((uint32_t)0b10 << 10);
    ret |= ((uint32_t)S << 12);
    ret |= ((uint32_t)option << 13);
    ret |= ((uint32_t)reg_m << 16);

    return (int)ret;
}

// TODO: ldrh, ldrb, ldrsw, strb, strh 는 중단

static int mov_to_sp(
    uint8_t reg_d,
    uint8_t reg_n)
{

    uint32_t ret = 0b10010001 << 24;

    ret |= (uint32_t)reg_d;
    ret |= ((uint32_t)reg_n << 5);

    return (int)ret;
}

static int mov_wide_imm(
    uint8_t reg_d,
    uint32_t imm16,
    uint8_t hw)
{

    uint32_t ret = 0b100100101 << 23;

    ret |= (uint32_t)reg_d;
    ret |= ((uint32_t)imm16 << 5);
    ret |= ((uint32_t)hw << 21);

    return (int)ret;
}

// todo ! N을 못 정함 p622
static int mov_bitmask_imm(
    uint8_t reg_d,
    uint8_t imms,
    uint8_t immr,
    uint8_t N)
{

    uint32_t ret = 0b101100100 << 23;

    ret |= (uint32_t)reg_d;
    ret |= ((uint32_t)0b11111 << 5);
    ret |= ((uint32_t)imms << 10);
    ret |= ((uint32_t)immr << 16);
    ret |= ((uint32_t)N << 22);

    return (int)ret;
}

static int mov_reg(
    uint8_t reg_d,
    uint8_t reg_m)
{

    uint32_t ret = 0b10101010 << 24;

    ret |= (uint32_t)reg_d;
    ret |= ((uint32_t)0b11111 << 5);
    ret |= ((uint32_t)reg_m << 16);

    return (int)ret;
}

static int movk(
    uint8_t reg_d,
    uint32_t imm16,
    uint8_t hw)
{

    uint32_t ret = 0b111100101 << 23;

    ret |= (uint32_t)reg_d;
    ret |= ((uint32_t)imm16 << 5);
    ret |= ((uint32_t)hw << 21);

    return (int)ret;
}

static int movn(
    uint8_t reg_d,
    uint32_t imm16,
    uint8_t hw)
{

    uint32_t ret = 0b100100101 << 23;

    ret |= (uint32_t)reg_d;
    ret |= ((uint32_t)imm16 << 5);
    ret |= ((uint32_t)hw << 21);

    return (int)ret;
}

static int movz(
    uint8_t reg_d,
    uint32_t imm16,
    uint8_t hw)
{

    uint32_t ret = 0b110100101 << 23;

    ret |= (uint32_t)reg_d;
    ret |= ((uint32_t)imm16 << 5);
    ret |= ((uint32_t)hw << 21);

    return (int)ret;
}

static int adr(
    uint8_t reg_d,
    uint8_t immhi,
    uint8_t immlo)
{

    uint32_t ret = 0b0001 << 28;

    ret |= (uint32_t)reg_d;
    ret |= ((uint32_t)immhi << 5);
    ret |= ((uint32_t)immlo << 29);

    return (int)ret;
}

static int adrp(
    uint8_t reg_d,
    uint8_t immhi,
    uint8_t immlo)
{

    uint32_t ret = 0b1001 << 28;

    ret |= (uint32_t)reg_d;
    ret |= ((uint32_t)immhi << 5);
    ret |= ((uint32_t)immlo << 29);

    return (int)ret;
}