#include "codegen.h"

#define ELF_EHDR_SIZE 64
#define ELF_PHDR_SIZE 56
#define ELF_IMAGE_HEADER_SIZE (ELF_EHDR_SIZE + ELF_PHDR_SIZE)
#define ELF_USER_BASE 0x0000000100000000ULL

static void elf_write_u16(uint8_t *dst, uint16_t value)
{
    dst[0] = (uint8_t)value;
    dst[1] = (uint8_t)(value >> 8);
}

static void elf_write_u32(uint8_t *dst, uint32_t value)
{
    dst[0] = (uint8_t)value;
    dst[1] = (uint8_t)(value >> 8);
    dst[2] = (uint8_t)(value >> 16);
    dst[3] = (uint8_t)(value >> 24);
}

static void elf_write_u64(uint8_t *dst, uint64_t value)
{
    elf_write_u32(dst, (uint32_t)value);
    elf_write_u32(dst + 4, (uint32_t)(value >> 32));
}

uint32_t codegen_insert(uint8_t *image, uint32_t image_capacity)
{
    if (image == 0 ||
        global_codegen_count == 0 ||
        global_codegen_count > MAX_CODEGEN_SIZE)
    {
        return 0;
    }

    uint32_t code_size = global_codegen_count * sizeof(uint32_t);
    uint32_t image_size = ELF_IMAGE_HEADER_SIZE + code_size;
    if (image_capacity < image_size)
    {
        return 0;
    }

    for (uint32_t i = 0; i < ELF_IMAGE_HEADER_SIZE; i++)
    {
        image[i] = 0;
    }

    image[0] = 0x7F;
    image[1] = 'E';
    image[2] = 'L';
    image[3] = 'F';
    image[4] = 2;
    image[5] = 1;
    image[6] = 1;

    elf_write_u16(image + 16, 2);                       // ET_EXEC
    elf_write_u16(image + 18, 183);                     // AArch64
    elf_write_u32(image + 20, 1);                       // EV_CURRENT
    elf_write_u64(image + 24, ELF_USER_BASE);           // Entry
    elf_write_u64(image + 32, ELF_EHDR_SIZE);           // Program headers
    elf_write_u16(image + 52, ELF_EHDR_SIZE);
    elf_write_u16(image + 54, ELF_PHDR_SIZE);
    elf_write_u16(image + 56, 1);

    uint8_t *phdr = image + ELF_EHDR_SIZE;
    elf_write_u32(phdr, 1);                             // PT_LOAD
    elf_write_u32(phdr + 4, 5);                         // PF_R | PF_X
    elf_write_u64(phdr + 8, ELF_IMAGE_HEADER_SIZE);     // File offset
    elf_write_u64(phdr + 16, ELF_USER_BASE);            // Virtual address
    elf_write_u64(phdr + 24, ELF_USER_BASE);            // Physical address
    elf_write_u64(phdr + 32, code_size);
    elf_write_u64(phdr + 40, code_size);
    elf_write_u64(phdr + 48, sizeof(uint32_t));

    uint8_t *code = image + ELF_IMAGE_HEADER_SIZE;
    for (uint32_t i = 0; i < global_codegen_count; i++)
    {
        elf_write_u32(code + i * sizeof(uint32_t), global_codegen_buffer[i]);
    }

    return image_size;
}