#include "main.h"
#include "defs.h"
#include "call.h"
#include "err_msg.h"

#include "lexer.h"
#include "memory.h"
#include "parser.h"
#include "ir.h"
#include "codegen.h"
#include "string.h"

#define ELF_IMAGE_HEADER_SIZE (64 + 56)
#define ELF_IMAGE_MAX_SIZE \
    (ELF_IMAGE_HEADER_SIZE + MAX_CODEGEN_SIZE * sizeof(uint32_t))

static uint8_t elf_image[ELF_IMAGE_MAX_SIZE];

static int8_t *source_line_grow(
    int8_t *line,
    uint32_t used_length,
    uint32_t current_capacity,
    uint32_t required_capacity,
    uint32_t *new_capacity)
{
    uint32_t capacity = current_capacity == 0 ? 64 : current_capacity;

    while (capacity < required_capacity)
    {
        if (capacity > (uint32_t)-1 / 2)
        {
            capacity = required_capacity;
            break;
        }
        capacity *= 2;
    }

    int8_t *grown_line = (int8_t *)axlib_malloc(capacity);
    if (grown_line == 0)
    {
        return 0;
    }

    if (line != 0)
    {
        axlib_memcpy(grown_line, line, used_length + 1);
        axlib_free(line);
    }
    else
    {
        grown_line[0] = '\0';
    }

    *new_capacity = capacity;
    return grown_line;
}

#if DEBUG_GEN_FLAG
static void debug_print_generated_code(void)
{
    write(STDIO, "%s", "Generated AArch64 machine code:\n");
    for (uint32_t i = 0; i < global_codegen_count; i++)
    {
        write(STDIO, "%s", "0x");
        write(STDIO, "%x", global_codegen_buffer[i]);
        write(STDIO, "%s", "\n");
    }
}
#endif

static uint8_t proc_src_line(
    token *token_arr,
    uint16_t *token_cnt_p,
    const int8_t *src_line,
    uint32_t src_line_len,
    uint16_t src_line_num)
{
    check_Lexer lxr_result = lexer(
        token_arr,
        src_line,
        src_line_len,
        src_line_num,
        *token_cnt_p);
    *token_cnt_p = lxr_result.lxr_past_token_cnt;

    if (lxr_result.lxr_error_code != LEXER_OK)
    {
        lxr_err(lxr_result.lxr_error_code, src_line);
    }

    return lxr_result.lxr_error_code == LEXER_OK;
}

int32_t main(int32_t argc, char **argv)
{
    if (argc < 2 || argv == 0 || argv[1] == 0)
    {
        compiler_err(COMPILER_ERR_SOURCE_NAME_MISSING);
        return 0;
    }

    char *compil_file_name = argv[1];

    int32_t src_file_fd = file_open(compil_file_name, 'r', 0);

    if (src_file_fd < 0)
    {
        compiler_err(COMPILER_ERR_SOURCE_OPEN_FAILED);
        return 0;
    }

    uint8_t has_error = 0;
    uint8_t is_eof = 0;
    uint8_t is_input_error = 0;
    uint8_t is_lexer_error = 0;

    token token_arr[MAX_TOKEN_ARR];
    axlib_memset(token_arr, 0, sizeof(token_arr));

    uint16_t token_cnt = 0;
    uint16_t src_line_num = 0;
    uint32_t src_line_len = 0;
    uint32_t src_line_capacity = 0;
    uint8_t skip_line_feed = 0;
    uint32_t src_read_offset = 0;
    int8_t src_chunk[64] = {0};
    int8_t *src_line_buf = source_line_grow(
        0,
        0,
        0,
        64,
        &src_line_capacity);
    uint8_t is_line_buffer_error = src_line_buf == 0;

    if (is_line_buffer_error)
    {
        file_close(src_file_fd);
        compiler_err(COMPILER_ERR_SOURCE_LINE_ALLOCATION_FAILED);
        return 0;
    }

    while (has_error == 0 && is_eof == 0)
    {
        int32_t read_result = axlib_read(
            src_file_fd,
            src_chunk,
            sizeof(src_chunk),
            src_read_offset);

        if (read_result < 0)
        {
            has_error = 1;
            is_input_error = 1;
            break;
        }
        if (read_result == 0)
        {
            is_eof = 1;

            if (src_line_len != 0)
            {
                if (src_line_num >= MAX_SOURCE_LINE)
                {
                    has_error = 1;
                }
                else
                {
                    uint8_t line_ok = proc_src_line(
                        token_arr,
                        &token_cnt,
                        src_line_buf,
                        src_line_len,
                        src_line_num);
                    if (!line_ok)
                    {
                        has_error = 1;
                        is_lexer_error = 1;
                    }
                }
            }
            break;
        }

        if (read_result > (int32_t)sizeof(src_chunk))
        {
            has_error = 1;
            is_input_error = 1;
            break;
        }

        src_read_offset += (uint32_t)read_result;

        for (int32_t chunk_index = 0;
             chunk_index < read_result;
             chunk_index++)
        {
            int8_t src_char =
                src_chunk[chunk_index];

            // 파일 공간의 끝은 0으로 채워지므로 이를 입력 종료로 처리
            if (src_char == '\0' || src_char == '@')
            {
                is_eof = 1;
                if (src_line_len != 0)
                {
                    if (src_line_num >= MAX_SOURCE_LINE)
                    {
                        has_error = 1;
                    }
                    else
                    {
                        uint8_t line_ok = proc_src_line(
                            token_arr,
                            &token_cnt,
                            src_line_buf,
                            src_line_len,
                            src_line_num);
                        if (!line_ok)
                        {
                            has_error = 1;
                            is_lexer_error = 1;
                        }
                    }
                }
                break;
            }

            if (skip_line_feed != 0)
            {
                skip_line_feed = 0;
                if (src_char == '\n')
                {
                    continue;
                }
            }

            if (src_char == '\r' ||
                src_char == '\n')
            {
                if (src_line_num >= MAX_SOURCE_LINE)
                {
                    has_error = 1;
                    break;
                }

                uint8_t line_ok = proc_src_line(
                    token_arr,
                    &token_cnt,
                    src_line_buf,
                    src_line_len,
                    src_line_num);
                if (!line_ok)
                {
                    has_error = 1;
                    is_lexer_error = 1;
                    break;
                }

                src_line_num++;
                src_line_len = 0;
                src_line_buf[0] = '\0';
                skip_line_feed = src_char == '\r';
                continue;
            }

            if (src_line_len > (uint32_t)-1 - 2)
            {
                has_error = 1;
                is_line_buffer_error = 1;
                break;
            }

            if (src_line_len + 2 > src_line_capacity)
            {
                uint32_t grown_capacity = 0;
                int8_t *grown_line = source_line_grow(
                    src_line_buf,
                    src_line_len,
                    src_line_capacity,
                    src_line_len + 2,
                    &grown_capacity);
                if (grown_line == 0)
                {
                    has_error = 1;
                    is_line_buffer_error = 1;
                    break;
                }
                src_line_buf = grown_line;
                src_line_capacity = grown_capacity;
            }

            src_line_buf[src_line_len] =
                src_char;
            src_line_len++;
            src_line_buf[src_line_len] = '\0';
        }
    }

    file_close(src_file_fd);
    axlib_free(src_line_buf);

    if (is_eof == 0)
    {
        has_error = 1;
    }

    // 만약에 에러가 나왔다면
    if (has_error != 0)
    {
        // 기본 메시지
        uint8_t error_code = COMPILER_ERR_SOURCE_LIMIT_EXCEEDED;

        // 만약에 입력 에러가 나왔다면
        if (is_input_error != 0)
        {
            error_code = COMPILER_ERR_SOURCE_READ_FAILED;
        }
        // 만약에 렉서 에러가 났다면
        else if (is_lexer_error != 0)
        {
            error_code = COMPILER_ERR_INVALID_SOURCE_TOKEN;
        }
        else if (is_line_buffer_error != 0)
        {
            error_code = COMPILER_ERR_SOURCE_LINE_ALLOCATION_FAILED;
        }

        compiler_err(error_code);
        return 0;
    }

    ast_node node_arr[MAX_PARSER_BUF];
    axlib_memset(node_arr, 0, sizeof(node_arr));

    check_Parser psr_result = parser(
        node_arr,
        token_arr,
        token_cnt);
    if (psr_result.error_code != PARSER_OK)
    {
        psr_err(psr_result.error_code);
        return 0;
    }

    write(STDIO, "%s", "parser ok, AST nodes: ");
    write(STDIO, "%u", (uint32_t)psr_result.node_pos);
    write(STDIO, "%s", "\n");

    check_Ir ir_result = ir_gen(
        node_arr,
        psr_result.node_pos);
    if (ir_result.error_code != IR_OK)
    {
        ir_err(ir_result.error_code);
        return 0;
    }

    write(STDIO, "%s", "IR generation ok, instructions: ");
    write(STDIO, "%u", (uint32_t)ir_result.ir_count);
    write(STDIO, "%s", "\n");

    check_Gen gen_result = codegen(global_ir_arr, 0);
    if (gen_result.error_code != CODEGEN_OK)
    {
        cg_err(gen_result.error_code);
        return 0;
    }

#if DEBUG_GEN_FLAG
    debug_print_generated_code();
#endif

    uint32_t elf_size = codegen_insert(
        elf_image,
        sizeof(elf_image));
    if (elf_size == 0)
    {
        compiler_err(COMPILER_ERR_ELF_GENERATION_FAILED);
        return 0;
    }

    uint32_t source_name_len = (uint32_t)axlib_strlen(compil_file_name);
    char elf_file_name[256];
    if (source_name_len + 4 >= sizeof(elf_file_name))
    {
        compiler_err(COMPILER_ERR_OUTPUT_FILE_NAME_TOO_LONG);
        return 0;
    }

    for (uint32_t i = 0; i < source_name_len; i++)
    {
        elf_file_name[i] = compil_file_name[i];
    }
    elf_file_name[source_name_len] = '.';
    elf_file_name[source_name_len + 1] = 'e';
    elf_file_name[source_name_len + 2] = 'l';
    elf_file_name[source_name_len + 3] = 'f';
    elf_file_name[source_name_len + 4] = '\0';

    file_create(elf_file_name, "0777", elf_size);
    int32_t elf_file_fd = file_open(elf_file_name, 'w', 0);
    if (elf_file_fd < 0)
    {
        compiler_err(COMPILER_ERR_ELF_FILE_OPEN_FAILED);
        return 0;
    }

    long write_result = axlib_write(elf_file_fd, elf_image, elf_size);
    file_close(elf_file_fd);
    if (write_result != (long)elf_size)
    {
        compiler_err(COMPILER_ERR_ELF_FILE_WRITE_FAILED);
        return 0;
    }

    return 0;
}