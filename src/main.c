#include "main.h"
#include "defs.h"
#include "call.h"
#include "debug.h"

#include "lexer.h"
#include "memory.h"
#include "parser.h"
#include "ir.h"
#include "codegen.h"

static uint8_t proc_src_line(
    token *token_arr,
    uint16_t *token_cnt_p,
    const int8_t src_line[64],
    uint16_t src_line_num)
{
    check_Lexer lxr_result = lexer(
        token_arr,
        src_line,
        src_line_num,
        *token_cnt_p);
    *token_cnt_p = lxr_result.lxr_past_token_cnt;

    if (lxr_result.lxr_error_code != LEXER_OK)
    {
        write(STDIO, "%s", "error code ");
        write(STDIO, "%u", (uint32_t)lxr_result.lxr_error_code);
        write(STDIO, "%s", ", source: ");
        write(STDIO, "%s", (const char *)src_line);
        write(STDIO, "%s", "\n");
    }

    return lxr_result.lxr_error_code == LEXER_OK;
}

static uint8_t proc_src_line_with_debug(
    token *token_arr,
    uint16_t *token_cnt_p,
    const int8_t src_line[64],
    uint16_t src_line_num,
    uint8_t *call_cnt_p)
{
    (*call_cnt_p)++;
    write(STDIO, "%s", "BEFORE proc_src_line #");
    write(STDIO, "%u", (uint32_t)*call_cnt_p);
    write(STDIO, "%s", ": ");
    write(STDIO, "%s", (const char *)src_line);
    write(STDIO, "%s", "\n");

    return proc_src_line(
        token_arr,
        token_cnt_p,
        src_line,
        src_line_num);
}

static int32_t create_test_src(void)
{
    // 파일을 생성하고
    file_create("test1", "0777", 4096);

    int32_t src_writer_fd = file_open("test1", 'u', 0);

    if (src_writer_fd < 0)
    {
        return src_writer_fd;
    }

    write(
        src_writer_fd,
        "%s",
        "int32 main(){int32 i = 0d0; \n while (i < 0d5) {i = i + 0d1;} return i;}");

    file_close(src_writer_fd);

    int32_t src_file_fd = file_open("test1", 'r', 0);

    if (src_file_fd < 0)
    {
        return src_file_fd;
    }

    write(
        STDIO,
        "%s",
        "test file created\n");
    return src_file_fd;
}

int32_t compiler_main(char *compil_file_name)
{
    (void)compil_file_name;

    write(
        STDIO,
        "%s",
        "compiler enter\n");

    int32_t src_file_fd = create_test_src();

    if (src_file_fd < 0)
    {
        write(
            STDIO,
            "%s",
            "compiler error: src file open failed\n");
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
    uint16_t src_line_len = 0;
    uint8_t skip_line_feed = 0;
    uint8_t proc_src_line_call_cnt = 0;
    uint32_t src_read_offset = 0;
    int8_t src_line_buf[64] = {0};
    int8_t src_chunk[64] = {0};

    while (has_error == 0 && is_eof == 0)
    {

        write(STDIO, "%s", "AAAA READ OFFSET : ");
        write(STDIO, "%u", src_read_offset);
        write(STDIO, "%s", "\n");

        int32_t read_result = axlib_read(
            src_file_fd,
            src_chunk,
            sizeof(src_chunk),
            src_read_offset);

        write(0, "%s", "src_chunk : ");
        write(0, "%s", src_chunk);
        write(0, "%s", "\n");

        write(STDIO, "%s", "READ RESULT : ");
        write(STDIO, "%d", read_result);
        write(STDIO, "%s", "\n");

        write(STDIO, "%s", "READ OFFSET : ");
        write(STDIO, "%u", src_read_offset);
        write(STDIO, "%s", "\n");

        write(STDIO, "%s", "CHUNK SIZE : ");
        write(STDIO, "%u", sizeof(src_chunk));
        write(STDIO, "%s", "\n");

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
                    uint8_t line_ok = proc_src_line_with_debug(
                        token_arr,
                        &token_cnt,
                        src_line_buf,
                        src_line_num,
                        &proc_src_line_call_cnt);
                    if (proc_src_line_call_cnt >= 3)
                    {
                        file_close(src_file_fd);
                        return 1;
                    }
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

        write(STDIO, "%s", "READ OFFSET AFTR: ");
        write(STDIO, "%u", src_read_offset);
        write(STDIO, "%s", "\n");

        for (int32_t chunk_index = 0;
             chunk_index < read_result;
             chunk_index++)
        {
            int8_t src_char =
                src_chunk[chunk_index];

            // 파일 공간의 끝은 0으로 채워지므로 이를 입력 종료로 처리
            if (src_char == '\0')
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
                        uint8_t line_ok = proc_src_line_with_debug(
                            token_arr,
                            &token_cnt,
                            src_line_buf,
                            src_line_num,
                            &proc_src_line_call_cnt);

                        if (proc_src_line_call_cnt >= 3)
                        {
                            file_close(src_file_fd);
                            return 1;
                        }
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

                write(0, "%s", "this ##\n");

                uint8_t line_ok = proc_src_line_with_debug(
                    token_arr,
                    &token_cnt,
                    src_line_buf,
                    src_line_num,
                    &proc_src_line_call_cnt);

                if (proc_src_line_call_cnt >= 3)
                {
                    file_close(src_file_fd);
                    return 1;
                }
                if (!line_ok)
                {
                    has_error = 1;
                    is_lexer_error = 1;
                    break;
                }

                src_line_num++;
                src_line_len = 0;

                axlib_memset(
                    src_line_buf,
                    0,
                    sizeof(src_line_buf));
                skip_line_feed = src_char == '\r';
                continue;
            }

            if (src_line_len >= 63)
            {
                has_error = 1;
                break;
            }
            src_line_buf[src_line_len] =
                src_char;
            src_line_len++;
        }
    }

    file_close(src_file_fd);

    if (is_eof == 0)
    {
        has_error = 1;
    }

    // 만약에 에러가 나왔다면
    if (has_error != 0)
    {
        // 기본 메시지
        const char *error_message_p =
            "compiler error: src line or file limit exceeded\n";

        // 만약에 입력 에러가 나왔다면
        if (is_input_error != 0)
        {
            error_message_p = "compiler error: src read failed\n";
        }
        // 만약에 렉서 에러가 났다면
        else if (is_lexer_error != 0)
        {
            error_message_p = "compiler error: invalid src token\n";
        }

        write(STDIO, "%s", error_message_p);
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
        write(STDIO, "%s", "compiler error: parser failed, code ");
        write(STDIO, "%u", (uint32_t)psr_result.error_code);
        write(STDIO, "%s", "\n");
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
        write(STDIO, "%s", "compiler error: IR generation failed, code ");
        write(STDIO, "%u", (uint32_t)ir_result.error_code);
        write(STDIO, "%s", "\n");
        return 0;
    }

    write(STDIO, "%s", "IR generation ok, instructions: ");
    write(STDIO, "%u", (uint32_t)ir_result.ir_count);
    write(STDIO, "%s", "\n");

    check_Gen gen_result = codegen(global_ir_arr, 0);
    if (gen_result.error_code != CODEGEN_OK)
    {
        write(STDIO, "%s", "compiler error: code generation failed, code ");
        write(STDIO, "%u", (uint32_t)gen_result.error_code);
        write(STDIO, "%s", "\n");
        return 0;
    }

#if DEBUG_GEN_FLAG == 1
    // 디버깅 설정이 켜져 있을 때 생성된 AArch64 명령어를 순서대로 출력한다.
    write(STDIO, "%s", "code generation ok, AArch64 words: ");
    write(STDIO, "%u", global_codegen_count);
    write(STDIO, "%s", "\n");

    for (uint32_t word_pos = 0; word_pos < global_codegen_count; word_pos++)
    {
        write(STDIO, "%u", word_pos);
        write(STDIO, "%s", ": 0x");
        write(STDIO, "%x", global_codegen_buffer[word_pos]);
        write(STDIO, "%s", "\n");
    }

#endif

    return 0;
}