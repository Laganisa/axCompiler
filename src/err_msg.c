/*
    컴파일 과정에서 나온 모든 에러 관련 메시지 출력 함수
*/

#include "err_msg.h"
#include "call.h"

void lxr_err(uint8_t error_code, const int8_t *src_line)
{
    char source_context[132];
    uint32_t i = 0;

    write(STDIO, "%s", "error code ");
    write(STDIO, "%u", (uint32_t)error_code);
    write(STDIO, "%s", ", source: ");

    while (i < sizeof(source_context) - 4 && src_line[i] != '\0')
    {
        source_context[i] = (char)src_line[i];
        i++;
    }

    if (src_line[i] != '\0')
    {
        source_context[i++] = '.';
        source_context[i++] = '.';
        source_context[i++] = '.';
    }
    source_context[i] = '\0';
    write(STDIO, "%s", source_context);
    write(STDIO, "%s", "\n");
}

void psr_err(uint8_t error_code)
{
    write(STDIO, "%s", "compiler error: parser failed, code ");
    write(STDIO, "%u", (uint32_t)error_code);
    write(STDIO, "%s", "\n");
}

void ir_err(uint8_t error_code)
{
    write(STDIO, "%s", "compiler error: IR generation failed, code ");
    write(STDIO, "%u", (uint32_t)error_code);
    write(STDIO, "%s", "\n");
}

void cg_err(uint8_t error_code)
{
    write(STDIO, "%s", "compiler error: code generation failed, code ");
    write(STDIO, "%u", (uint32_t)error_code);
    write(STDIO, "%s", "\n");
}

void compiler_err(uint8_t error_code)
{
    switch (error_code)
    {
    case COMPILER_ERR_SOURCE_NAME_MISSING:
        write(STDIO, "%s", "compiler error: source file name is missing\n");
        break;
    case COMPILER_ERR_SOURCE_OPEN_FAILED:
        write(STDIO, "%s", "compiler error: src file open failed\n");
        break;
    case COMPILER_ERR_SOURCE_READ_FAILED:
        write(STDIO, "%s", "compiler error: src read failed\n");
        break;
    case COMPILER_ERR_INVALID_SOURCE_TOKEN:
        write(STDIO, "%s", "compiler error: invalid src token\n");
        break;
    case COMPILER_ERR_SOURCE_LIMIT_EXCEEDED:
        write(STDIO, "%s", "compiler error: src line or file limit exceeded\n");
        break;
    case COMPILER_ERR_ELF_GENERATION_FAILED:
        write(STDIO, "%s", "compiler error: ELF generation failed\n");
        break;
    case COMPILER_ERR_OUTPUT_FILE_NAME_TOO_LONG:
        write(STDIO, "%s", "compiler error: output file name is too long\n");
        break;
    case COMPILER_ERR_ELF_FILE_OPEN_FAILED:
        write(STDIO, "%s", "compiler error: ELF file open failed\n");
        break;
    case COMPILER_ERR_ELF_FILE_WRITE_FAILED:
        write(STDIO, "%s", "compiler error: ELF file write failed\n");
        break;
    case COMPILER_ERR_SOURCE_LINE_ALLOCATION_FAILED:
        write(STDIO, "%s", "compiler error: source line buffer allocation failed\n");
        break;
    default:
        write(STDIO, "%s", "compiler error: unknown error\n");
        break;
    }
}
