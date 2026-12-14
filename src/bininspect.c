#include "bininspect.h"

#include <errno.h>
#include <math.h>
#include <string.h>

static uint32_t crc32_step(uint32_t crc, unsigned char byte)
{
    crc ^= (uint32_t)byte;
    for (int bit = 0; bit < 8; ++bit) {
        uint32_t mask = (uint32_t)(-(int32_t)(crc & 1U));
        crc = (crc >> 1) ^ (0xEDB88320U & mask);
    }
    return crc;
}

static int is_printable_or_whitespace(unsigned char byte)
{
    if (byte >= 0x20U && byte <= 0x7eU) {
        return 1;
    }
    return byte == '\n' || byte == '\r' || byte == '\t';
}

void bininspect_init(struct bininspect_analysis *state)
{
    if (state == NULL) {
        return;
    }
    memset(state, 0, sizeof *state);
    state->crc32 = 0xFFFFFFFFU;
    state->fnv1a64 = 14695981039346656037ULL;
}

int bininspect_feed(struct bininspect_analysis *state, const void *data, size_t len)
{
    if (state == NULL || (data == NULL && len != 0)) {
        errno = EINVAL;
        return -1;
    }
    if (len == 0) {
        return 0;
    }
    if ((uintmax_t)len > UINTMAX_MAX - state->size) {
        errno = EOVERFLOW;
        return -1;
    }

    const unsigned char *bytes = (const unsigned char *)data;
    size_t available = (size_t)BININSPECT_PREVIEW_SIZE - state->preview_size;
    size_t copy = len < available ? len : available;

    if (copy > 0) {
        memcpy(state->preview + state->preview_size, bytes, copy);
        state->preview_size += copy;
    }
    state->size += (uintmax_t)len;

    for (size_t i = 0; i < len; ++i) {
        unsigned char b = bytes[i];
        ++state->frequencies[b];
        state->crc32 = crc32_step(state->crc32, b);
        state->fnv1a64 ^= (uint64_t)b;
        state->fnv1a64 *= 1099511628211ULL;
        if (b == 0U) {
            ++state->nul_bytes;
        }
        if (is_printable_or_whitespace(b)) {
            ++state->printable_ascii;
        }
    }

    return 0;
}

int bininspect_analyze_stream(FILE *input, struct bininspect_analysis *state)
{
    if (input == NULL || state == NULL) {
        errno = EINVAL;
        return -1;
    }

    unsigned char buffer[BININSPECT_CHUNK_SIZE];
    size_t count;

    while ((count = fread(buffer, 1, sizeof buffer, input)) != 0) {
        if (bininspect_feed(state, buffer, count) != 0) {
            return -1;
        }
    }

    return ferror(input) ? -1 : 0;
}

uint32_t bininspect_crc32(const struct bininspect_analysis *state)
{
    if (state == NULL) {
        return 0U;
    }
    return state->crc32 ^ 0xFFFFFFFFU;
}

static int has_prefix(const struct bininspect_analysis *state,
                      const unsigned char *magic,
                      size_t magic_len)
{
    return state->preview_size >= magic_len &&
           memcmp(state->preview, magic, magic_len) == 0;
}

static const char *identify_elf(const struct bininspect_analysis *state)
{
    if (state->preview_size >= 6) {
        unsigned char ei_class = state->preview[4];
        unsigned char ei_data = state->preview[5];
        if (ei_class == 2 && ei_data == 1) {
            return "ELF64-LE";
        }
        if (ei_class == 2 && ei_data == 2) {
            return "ELF64-BE";
        }
        if (ei_class == 1 && ei_data == 1) {
            return "ELF32-LE";
        }
        if (ei_class == 1 && ei_data == 2) {
            return "ELF32-BE";
        }
    }
    return "ELF";
}

const char *bininspect_identify(const struct bininspect_analysis *state)
{
    if (state == NULL || state->size == 0) {
        return "empty";
    }

    static const unsigned char png_magic[] = {0x89, 'P', 'N', 'G', 0x0d, 0x0a, 0x1a, 0x0a};
    static const unsigned char jpeg_magic[] = {0xff, 0xd8, 0xff};
    static const unsigned char gif87_magic[] = {'G', 'I', 'F', '8', '7', 'a'};
    static const unsigned char gif89_magic[] = {'G', 'I', 'F', '8', '9', 'a'};
    static const unsigned char riff_magic[] = {'R', 'I', 'F', 'F'};
    static const unsigned char webp_magic[] = {'W', 'E', 'B', 'P'};
    static const unsigned char elf_magic[] = {0x7f, 'E', 'L', 'F'};
    static const unsigned char pe_magic[] = {'M', 'Z'};
    static const unsigned char pdf_magic[] = {'%', 'P', 'D', 'F', '-'};
    static const unsigned char zip_local[] = {'P', 'K', 0x03, 0x04};
    static const unsigned char zip_empty[] = {'P', 'K', 0x05, 0x06};
    static const unsigned char gzip_magic[] = {0x1f, 0x8b, 0x08};
    static const unsigned char sqlite_magic[] = {
        'S', 'Q', 'L', 'i', 't', 'e', ' ', 'f', 'o', 'r', 'm', 'a', 't', ' ', '3', 0x00
    };
    static const unsigned char wasm_magic[] = {0x00, 'a', 's', 'm', 0x01, 0x00, 0x00, 0x00};
    static const unsigned char macho_le64[] = {0xcf, 0xfa, 0xed, 0xfe};
    static const unsigned char macho_le32[] = {0xce, 0xfa, 0xed, 0xfe};
    static const unsigned char macho_be64[] = {0xfe, 0xed, 0xfa, 0xcf};
    static const unsigned char macho_be32[] = {0xfe, 0xed, 0xfa, 0xce};

    if (has_prefix(state, png_magic, sizeof png_magic)) {
        return "PNG";
    }
    if (has_prefix(state, jpeg_magic, sizeof jpeg_magic)) {
        return "JPEG";
    }
    if (has_prefix(state, gif87_magic, sizeof gif87_magic) ||
        has_prefix(state, gif89_magic, sizeof gif89_magic)) {
        return "GIF";
    }
    if (state->preview_size >= 12 &&
        memcmp(state->preview, riff_magic, sizeof riff_magic) == 0 &&
        memcmp(state->preview + 8, webp_magic, sizeof webp_magic) == 0) {
        return "WebP";
    }
    if (has_prefix(state, elf_magic, sizeof elf_magic)) {
        return identify_elf(state);
    }
    if (has_prefix(state, macho_le64, sizeof macho_le64) ||
        has_prefix(state, macho_be64, sizeof macho_be64)) {
        return "Mach-O-64";
    }
    if (has_prefix(state, macho_le32, sizeof macho_le32) ||
        has_prefix(state, macho_be32, sizeof macho_be32)) {
        return "Mach-O-32";
    }
    if (has_prefix(state, pe_magic, sizeof pe_magic)) {
        return "PE/DOS";
    }
    if (has_prefix(state, pdf_magic, sizeof pdf_magic)) {
        return "PDF";
    }
    if (has_prefix(state, zip_local, sizeof zip_local) ||
        has_prefix(state, zip_empty, sizeof zip_empty)) {
        return "ZIP";
    }
    if (has_prefix(state, gzip_magic, sizeof gzip_magic)) {
        return "gzip";
    }
    if (has_prefix(state, sqlite_magic, sizeof sqlite_magic)) {
        return "SQLite3";
    }
    if (has_prefix(state, wasm_magic, sizeof wasm_magic)) {
        return "WASM";
    }
    if (state->nul_bytes == 0 && state->printable_ascii == state->size) {
        return "ASCII text";
    }

    return "unknown";
}

void bininspect_compute_metrics(const struct bininspect_analysis *state,
                                struct bininspect_metrics *metrics)
{
    if (state == NULL || metrics == NULL) {
        return;
    }

    unsigned int distinct = 0;
    double entropy = 0.0;

    if (state->size > 0) {
        for (size_t i = 0; i < BININSPECT_BYTE_VALUES; ++i) {
            if (state->frequencies[i] != 0) {
                double p = (double)state->frequencies[i] / (double)state->size;
                ++distinct;
                entropy -= p * log2(p);
            }
        }
        /* Clamp tiny negative -0.0 from floating-point rounding. */
        if (entropy < 0.0) {
            entropy = 0.0;
        }
    }

    metrics->distinct_bytes = distinct;
    metrics->entropy = entropy;
    metrics->ascii_ratio = state->size > 0
                               ? (double)state->printable_ascii / (double)state->size
                               : 0.0;
    metrics->signature = bininspect_identify(state);

    if (state->size == 0) {
        metrics->classification = "empty";
    } else if (state->nul_bytes == 0 && metrics->ascii_ratio >= 0.95) {
        metrics->classification = "text";
    } else if (entropy >= 7.2) {
        metrics->classification = "compressed/encrypted";
    } else if (entropy <= 1.5 && distinct <= 8) {
        metrics->classification = "low-entropy/sparse";
    } else {
        metrics->classification = "binary/structured";
    }
}
