#include "../../include/codegen.h"

static int sub_imm(
    uint8_t reg_d,
    uint8_t reg_n,
    uint16_t imm12,
    uint8_t sft)
{

    uint32_t ret = 0b11010001 << 24;

    ret |= (uint32_t)reg_d;
    ret |= ((uint32_t)reg_n << 5);
    ret |= ((uint32_t)imm12 << 10);
    ret |= ((uint32_t)sft << 22);

    return (int)ret;
}

static int sub_reg(
    uint8_t reg_d,
    uint8_t reg_n,
    uint8_t reg_m,
    uint16_t imm6,
    uint8_t sft)
{

    uint32_t ret = 0b11001011 << 24;

    ret |= (uint32_t)reg_d;
    ret |= ((uint32_t)reg_n << 5);
    ret |= ((uint32_t)imm6 << 10);
    ret |= ((uint32_t)reg_m << 16);
    ret |= ((uint32_t)sft << 22);

    return (int)ret;
}

static int mvn(
    uint8_t reg_d,
    uint8_t imm6,
    uint8_t reg_m,
    uint8_t sft)
{

    uint32_t ret = 0b10101010001 << 21;

    ret |= (uint32_t)reg_d;
    ret |= ((uint32_t)0b11111 << 5);
    ret |= ((uint32_t)imm6 << 10);
    ret |= ((uint32_t)reg_m << 16);
    ret |= ((uint32_t)sft << 22);

    return (int)ret;
}

// todo N 미정
static int orr_imm(
    uint8_t reg_d,
    uint8_t reg_n,
    uint8_t imms,
    uint16_t immr,
    uint8_t N)
{

    uint32_t ret = 0b101100100 << 23;

    ret |= (uint32_t)reg_d;
    ret |= ((uint32_t)reg_n << 5);
    ret |= ((uint32_t)imms << 10);
    ret |= ((uint32_t)immr << 16);
    ret |= ((uint32_t)N << 22);

    return (int)ret;
}

static int orr_reg(
    uint8_t reg_d,
    uint8_t reg_n,
    uint8_t reg_m,
    uint16_t imm6,
    uint8_t sft)
{

    uint32_t ret = 0b10101010 << 24;

    ret |= (uint32_t)reg_d;
    ret |= ((uint32_t)reg_n << 5);
    ret |= ((uint32_t)imm6 << 10);
    ret |= ((uint32_t)reg_m << 16);
    ret |= ((uint32_t)sft << 22);

    return (int)ret;
}

static int mul(
    uint8_t reg_d,
    uint8_t reg_n,
    uint8_t reg_m)
{

    uint32_t ret = 0b10011011 << 24;

    ret |= (uint32_t)reg_d;
    ret |= ((uint32_t)reg_n << 5);
    ret |= ((uint32_t)0b11111 << 10);
    ret |= ((uint32_t)reg_m << 16);

    return (int)ret;
}

static int sdiv(
    uint8_t reg_d,
    uint8_t reg_n,
    uint8_t reg_m)
{

    uint32_t ret = 0b10011010110 << 21;

    ret |= (uint32_t)reg_d;
    ret |= ((uint32_t)reg_n << 5);
    ret |= ((uint32_t)0b000011 << 10);
    ret |= ((uint32_t)reg_m << 16);

    return (int)ret;
}

static int udiv(
    uint8_t reg_d,
    uint8_t reg_n,
    uint8_t reg_m)
{

    uint32_t ret = 0b10011010110 << 21;

    ret |= (uint32_t)reg_d;
    ret |= ((uint32_t)reg_n << 5);
    ret |= ((uint32_t)0b000010 << 10);
    ret |= ((uint32_t)reg_m << 16);

    return (int)ret;
}

// todo N 미정
static int eor_imm(
    uint8_t reg_d,
    uint8_t reg_n,
    uint8_t imms,
    uint16_t immr,
    uint8_t N)
{

    uint32_t ret = 0b110100100 << 23;

    ret |= (uint32_t)reg_d;
    ret |= ((uint32_t)reg_n << 5);
    ret |= ((uint32_t)imms << 10);
    ret |= ((uint32_t)immr << 16);
    ret |= ((uint32_t)N << 22);

    return (int)ret;
}

static int eor_reg(
    uint8_t reg_d,
    uint8_t reg_n,
    uint8_t reg_m,
    uint16_t imm6,
    uint8_t sft)
{

    uint32_t ret = 0b11001010 << 24;

    ret |= (uint32_t)reg_d;
    ret |= ((uint32_t)reg_n << 5);
    ret |= ((uint32_t)imm6 << 10);
    ret |= ((uint32_t)reg_m << 16);
    ret |= ((uint32_t)sft << 22);

    return (int)ret;
}

static int add_imm(
    uint8_t reg_d,
    uint8_t reg_n,
    uint16_t imm12,
    uint8_t sft)
{
    if (reg_d > 31 || reg_n > 31 ||
        imm12 > 4095 || sft > 1)
    {
        return -1;
    }

    uint32_t ret = 0b1001000100000000 << 16;

    ret |= (uint32_t)reg_d;
    ret |= ((uint32_t)reg_n << 5);
    ret |= ((uint32_t)imm12 << 10);
    ret |= ((uint32_t)sft << 22);

    return (int)ret;
}

static int add_reg(
    uint8_t reg_d,
    uint8_t reg_n,
    uint8_t reg_m,
    uint8_t imm6,
    uint8_t sft)
{
    if (reg_d > 31 || reg_n > 31 || reg_m > 31 ||
        imm6 > 63 || sft > 2)
    {
        return -1;
    }

    uint32_t ret = 0b1000101100000000 << 16;

    ret |= (uint32_t)reg_d;
    ret |= ((uint32_t)reg_n << 5);
    ret |= ((uint32_t)imm6 << 10);
    ret |= ((uint32_t)reg_m << 16);
    ret |= ((uint32_t)sft << 22);

    return (int)ret;
}

int codegen_add_sub(
    uint8_t op,
    uint8_t reg_d,
    uint8_t reg_n,
    uint64_t operand,
    uint8_t operand_kind,
    uint32_t *instruction)
{
    if (instruction == 0 ||
        (op != IR_ADD && op != IR_SUB) ||
        reg_d > 31 ||
        reg_n > 31)
    {
        return 0;
    }

    int encoded;

    if (operand_kind == CODEGEN_OPERAND_IMM)
    {
        uint8_t shift = 0;
        uint64_t imm12 = operand;

        if (imm12 > 0xFFFu)
        {
            if ((operand & 0xFFFu) != 0 ||
                (operand >> 12) > 0xFFFu)
            {
                return 0;
            }

            imm12 = operand >> 12;
            shift = 1;
        }

        encoded = op == IR_ADD
                      ? add_imm(reg_d, reg_n, (uint16_t)imm12, shift)
                      : sub_imm(reg_d, reg_n, (uint16_t)imm12, shift);
    }
    else if (operand_kind == CODEGEN_OPERAND_REG)
    {
        if (operand > 31)
        {
            return 0;
        }

        encoded = op == IR_ADD
                      ? add_reg(reg_d, reg_n, (uint8_t)operand, 0, 0)
                      : sub_reg(reg_d, reg_n, (uint8_t)operand, 0, 0);
    }
    else
    {
        return 0;
    }

    *instruction = (uint32_t)encoded;
    return 1;
}

static int and_imm(
    uint8_t reg_d,
    uint8_t reg_n,
    uint8_t imms,
    uint8_t immr,
    uint8_t N)
{

    uint32_t ret = 0b1001001000000000 << 16;

    ret |= (uint32_t)reg_d;
    ret |= ((uint32_t)reg_n << 5);
    ret |= ((uint32_t)imms << 10);
    ret |= ((uint32_t)immr << 16);
    ret |= ((uint32_t)N << 22);

    return (int)ret;
}

static int and_reg(
    uint8_t reg_d,
    uint8_t reg_n,
    uint8_t reg_m,
    uint8_t imm6,
    uint8_t N)
{

    uint32_t ret = 0b1000101000000000 << 16;

    ret |= (uint32_t)reg_d;
    ret |= ((uint32_t)reg_n << 5);
    ret |= ((uint32_t)imm6 << 10);
    ret |= ((uint32_t)reg_m << 16);
    ret |= ((uint32_t)N << 21);

    return (int)ret;
}

// todo 미정 p611
static int lsl_imm(
    uint8_t reg_d,
    uint8_t reg_n,
    uint8_t immr,
    uint8_t N)
{

    uint32_t ret = 0b11010011 << 24;

    ret |= (uint32_t)reg_d;
    ret |= ((uint32_t)reg_n << 5);
    ret |= ((uint32_t)0b0 << 10);
    ret |= ((uint32_t)immr << 16);
    ret |= ((uint32_t)N << 22);

    return (int)ret;
}

static int lsl_reg(
    uint8_t reg_d,
    uint8_t reg_n,
    uint8_t reg_m)
{

    uint32_t ret = 0b10011010110 << 21;

    ret |= (uint32_t)reg_d;
    ret |= ((uint32_t)reg_n << 5);
    ret |= ((uint32_t)0b001000 << 10);
    ret |= ((uint32_t)reg_m << 16);

    return (int)ret;
}

// todo N을 1로 p614
static int lsr_imm(
    uint8_t reg_d,
    uint8_t reg_n,
    uint8_t immr,
    uint8_t N)
{

    uint32_t ret = 0b11010011 << 24;

    ret |= (uint32_t)reg_d;
    ret |= ((uint32_t)reg_n << 5);
    ret |= ((uint32_t)0b111111 << 10);
    ret |= ((uint32_t)immr << 16);
    ret |= ((uint32_t)N << 22);

    return (int)ret;
}

static int lsr_reg(
    uint8_t reg_d,
    uint8_t reg_n,
    uint8_t reg_m)
{

    uint32_t ret = 0b10011010110 << 21;

    ret |= (uint32_t)reg_d;
    ret |= ((uint32_t)reg_n << 5);
    ret |= ((uint32_t)0b001001 << 10);
    ret |= ((uint32_t)reg_m << 16);

    return (int)ret;
}

static int lslv(
    uint8_t reg_d,
    uint8_t reg_n,
    uint8_t reg_m)
{

    uint32_t ret = 0b10011010110 << 21;

    ret |= (uint32_t)reg_d;
    ret |= ((uint32_t)reg_n << 5);
    ret |= ((uint32_t)0b001000 << 10);
    ret |= ((uint32_t)reg_m << 16);

    return (int)ret;
}

static int lsrv(
    uint8_t reg_d,
    uint8_t reg_n,
    uint8_t reg_m)
{

    uint32_t ret = 0b10011010110 << 21;

    ret |= (uint32_t)reg_d;
    ret |= ((uint32_t)reg_n << 5);
    ret |= ((uint32_t)0b001001 << 10);
    ret |= ((uint32_t)reg_m << 16);

    return (int)ret;
}

static int asrv(
    uint8_t reg_d,
    uint8_t reg_n,
    uint8_t reg_m)
{

    uint32_t ret = 0b10011010110 << 21;

    ret |= (uint32_t)reg_d;
    ret |= ((uint32_t)reg_n << 5);
    ret |= ((uint32_t)0b001010 << 10);
    ret |= ((uint32_t)reg_m << 16);

    return (int)ret;
}

// todo 미완 p429
// ! 1 대입하기
static int asr_imm(
    uint8_t reg_d,
    uint8_t reg_n,
    uint8_t reg_m)
{

    uint32_t ret = 0b1001101011000000001010 << 10;

    ret |= (uint32_t)reg_d;
    ret |= ((uint32_t)reg_n << 5);
    ret |= ((uint32_t)reg_m << 16);

    return (int)ret;
}

static int asr_reg(
    uint8_t reg_d,
    uint8_t reg_n,
    uint8_t reg_m)
{

    uint32_t ret = 0b1001101011000000001010 << 10;

    ret |= (uint32_t)reg_d;
    ret |= ((uint32_t)reg_n << 5);
    ret |= ((uint32_t)reg_m << 16);

    return (int)ret;
}