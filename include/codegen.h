#ifndef _COMPIL_CODEGEN_H_
#define _COMPIL_CODEGEN_H_

#include "kernel.h"
#include "defs.h"
#include "types.h"
#include "ir.h"

// 코드젠 확인 코드
typedef struct check_Gen
{
    uint8_t error_code;  // 코드젠 에러코드
    uint16_t pos;        // 방금 파싱한 함수의 배열 내 위치
    uint16_t node_pos;   // 노드 배열의 어디까지 채워져 있는지
    uint16_t gen_is_end; // 함수 종료코드

} check_Gen;

check_Gen codegen(ir *ir_arr, char *compil_file_name);

#endif