#ifndef _COMPIL_CODEGEN_H_
#define _COMPIL_CODEGEN_H_

#include "kernel.h"
#include "defs.h"
#include "types.h"
#include "ir.h"

#define MAX_CODEGEN_SIZE (MAX_IR_SIZE * 9)

enum CODEGEN_OPERAND_KIND
{
    CODEGEN_OPERAND_IMM = 0,
    CODEGEN_OPERAND_REG = 1,
};

enum CODEGEN_ERROR_CODE
{
    CODEGEN_OK = 1,
    CODEGEN_ERROR_INVALID_INPUT,
    CODEGEN_ERROR_BUFFER_FULL,
    CODEGEN_ERROR_REGISTER_EXHAUSTED,
    CODEGEN_ERROR_UNSUPPORTED_IR,
    CODEGEN_ERROR_INVALID_LABEL,
    CODEGEN_ERROR_INVALID_OPERAND,
};

/* 코드젠 결과. 인덱스마다 AArch64 명령어 1개가 들어간다. */
extern uint32_t global_codegen_buffer[MAX_CODEGEN_SIZE];
extern uint32_t global_codegen_count;

// 코드젠 확인 코드
typedef struct check_Gen
{
    uint8_t error_code;  // 코드젠 에러코드
    uint16_t pos;        // 방금 파싱한 함수의 배열 내 위치
    uint16_t node_pos;   // 노드 배열의 어디까지 채워져 있는지
    uint16_t gen_is_end; // 함수 종료코드

} check_Gen;

int codegen_add_sub(
    uint8_t op,
    uint8_t reg_d,
    uint8_t reg_n,
    uint64_t opnd,
    uint8_t opnd_kind,
    uint32_t *ins_word);

check_Gen codegen(ir *ir_arr, char *out_name);

/* Writes an ELF64 AArch64 image and returns its size, or 0 on failure. */
uint32_t codegen_insert(uint8_t *image, uint32_t image_capacity);

#endif