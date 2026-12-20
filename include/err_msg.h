#ifndef __COMPILER_ERR_MSG_H__
#define __COMPILER_ERR_MSG_H__

#include "kernel.h"

enum COMPILER_ERROR_CODE
{
    COMPILER_ERR_SOURCE_NAME_MISSING = 1,
    COMPILER_ERR_SOURCE_OPEN_FAILED,
    COMPILER_ERR_SOURCE_READ_FAILED,
    COMPILER_ERR_INVALID_SOURCE_TOKEN,
    COMPILER_ERR_SOURCE_LIMIT_EXCEEDED,
    COMPILER_ERR_ELF_GENERATION_FAILED,
    COMPILER_ERR_OUTPUT_FILE_NAME_TOO_LONG,
    COMPILER_ERR_ELF_FILE_OPEN_FAILED,
    COMPILER_ERR_ELF_FILE_WRITE_FAILED,
    COMPILER_ERR_SOURCE_LINE_ALLOCATION_FAILED,
};

void lxr_err(uint8_t error_code, const int8_t *src_line);
void psr_err(uint8_t error_code);
void ir_err(uint8_t error_code);
void cg_err(uint8_t error_code);
void compiler_err(uint8_t error_code);

#endif
