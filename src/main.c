#include "bininspect.h"

#include <ctype.h>
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BININSPECT_VERSION "2.0.0"

static void print_usage(FILE *stream)
{
    fputs("Usage: bininspect [--json] [--strings [MIN_LEN]] FILE | -\n"
          "       bininspect --help | --version\n",
          stream);
}

static void print_json_string(const char *text)
{
    putchar('"');
    for (const unsigned char *p = (const unsigned char *)text; *p != '\0'; ++p) {
        unsigned char c = *p;
        switch (c) {
        case '"':
            fputs("\\\"", stdout);
            break;
        case '\\':
            fputs("\\\\", stdout);
            break;
        case '\b':
            fputs("\\b", stdout);
            break;
        case '\f':
            fputs("\\f", stdout);
            break;
        case '\n':
            fputs("\\n", stdout);
            break;
        case '\r':
            fputs("\\r", stdout);
            break;
        case '\t':
            fputs("\\t", stdout);
            break;
        default:
            if (c < 0x20U) {
                printf("\\u%04x", (unsigned int)c);
            } else {
                putchar((int)c);
            }
            break;
        }
    }
    putchar('"');
}

static void print_human_report(const struct bininspect_analysis *state,
                               const struct bininspect_metrics *metrics)
{
    uint32_t crc = bininspect_crc32(state);

    printf("Size: %" PRIuMAX " bytes\n", state->size);
    printf("Signature: %s\n", metrics->signature);
    printf("Classification: %s\n", metrics->classification);
    printf("Distinct bytes: %u / 256\n", metrics->distinct_bytes);
    printf("Entropy: %.3f bits/byte\n", metrics->entropy);
    printf("Printable ASCII: %.1f%%\n", metrics->ascii_ratio * 100.0);
    printf("CRC-32: 0x%08" PRIx32 "\n", crc);
    printf("FNV-1a-64: 0x%016" PRIx64 "\n", state->fnv1a64);

    if (state->preview_size != 0) {
        size_t shown = state->preview_size < 32 ? state->preview_size : 32;
        printf("First %zu bytes:", shown);
        for (size_t i = 0; i < shown; ++i) {
            printf(" %02x", (unsigned int)state->preview[i]);
        }
        fputs("  |", stdout);
        for (size_t i = 0; i < shown; ++i) {
            unsigned char b = state->preview[i];
            putchar((b >= 0x20U && b <= 0x7eU) ? (int)b : '.');
        }
        puts("|");
    }
}

static void print_json_report(const char *target,
                              const struct bininspect_analysis *state,
                              const struct bininspect_metrics *metrics)
{
    uint32_t crc = bininspect_crc32(state);
    char crc_hex[11];
    char fnv_hex[19];
    snprintf(crc_hex, sizeof crc_hex, "0x%08" PRIx32, crc);
    snprintf(fnv_hex, sizeof fnv_hex, "0x%016" PRIx64, state->fnv1a64);

    fputs("{\n  \"input\": ", stdout);
    print_json_string(target);
    printf(",\n  \"sizeBytes\": %" PRIuMAX ",\n", state->size);
    fputs("  \"signature\": ", stdout);
    print_json_string(metrics->signature);
    fputs(",\n  \"classification\": ", stdout);
    print_json_string(metrics->classification);
    printf(",\n  \"distinctBytes\": %u,\n", metrics->distinct_bytes);
    printf("  \"entropyBitsPerByte\": %.6f,\n", metrics->entropy);
    printf("  \"printableAsciiRatio\": %.6f,\n", metrics->ascii_ratio);
    printf("  \"crc32\": \"%s\",\n", crc_hex);
    printf("  \"fnv1a64\": \"%s\",\n", fnv_hex);
    fputs("  \"previewHex\": \"", stdout);
    for (size_t i = 0; i < state->preview_size; ++i) {
        printf("%02x", (unsigned int)state->preview[i]);
    }
    fputs("\"\n}\n", stdout);
}

static int dump_strings(FILE *input, size_t min_len)
{
    enum { MAX_STRING_PREVIEW = 4096 };
    char run[MAX_STRING_PREVIEW];
    size_t run_len = 0;
    uintmax_t offset = 0;
    uintmax_t start_offset = 0;
    unsigned char buffer[BININSPECT_CHUNK_SIZE];
    size_t count;

    while ((count = fread(buffer, 1, sizeof buffer, input)) != 0) {
        for (size_t i = 0; i < count; ++i) {
            unsigned char b = buffer[i];
            if (b >= 0x20U && b <= 0x7eU) {
                if (run_len == 0) {
                    start_offset = offset;
                }
                if (run_len < sizeof run - 1) {
                    run[run_len++] = (char)b;
                }
            } else {
                if (run_len >= min_len) {
                    run[run_len] = '\0';
                    printf("0x%08" PRIxMAX ": %s\n", start_offset, run);
                }
                run_len = 0;
            }
            ++offset;
        }
    }

    if (ferror(input)) {
        return -1;
    }
    if (run_len >= min_len) {
        run[run_len] = '\0';
        printf("0x%08" PRIxMAX ": %s\n", start_offset, run);
    }
    return 0;
}

static int parse_min_len(const char *arg, size_t *out)
{
    if (arg == NULL || *arg == '\0') {
        return -1;
    }
    char *end = NULL;
    errno = 0;
    unsigned long parsed = strtoul(arg, &end, 10);
    if (errno != 0 || end == arg || *end != '\0' || parsed == 0 || parsed > 1024) {
        return -1;
    }
    *out = (size_t)parsed;
    return 0;
}

int main(int argc, char **argv)
{
    int json_mode = 0;
    int strings_mode = 0;
    size_t min_len = 4;
    const char *target = NULL;

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--help") == 0) {
            print_usage(stdout);
            return 0;
        }
        if (strcmp(argv[i], "--version") == 0) {
            puts("bininspect " BININSPECT_VERSION);
            return 0;
        }
        if (strcmp(argv[i], "--json") == 0) {
            json_mode = 1;
        } else if (strcmp(argv[i], "--strings") == 0) {
            strings_mode = 1;
            if (i + 1 < argc && isdigit((unsigned char)argv[i + 1][0])) {
                if (parse_min_len(argv[i + 1], &min_len) != 0) {
                    fputs("Invalid --strings minimum length (expected 1..1024)\n", stderr);
                    return 2;
                }
                ++i;
            }
        } else if (argv[i][0] == '-' && argv[i][1] != '\0') {
            fprintf(stderr, "Unknown option: %s\n", argv[i]);
            print_usage(stderr);
            return 2;
        } else if (target == NULL) {
            target = argv[i];
        } else {
            fputs("Too many positional arguments\n", stderr);
            print_usage(stderr);
            return 2;
        }
    }

    if (target == NULL || (json_mode && strings_mode)) {
        print_usage(stderr);
        return 2;
    }

    FILE *input = stdin;
    if (strcmp(target, "-") != 0) {
        input = fopen(target, "rb");
        if (input == NULL) {
            perror(target);
            return 1;
        }
    }

    int status = 0;
    if (strings_mode) {
        status = dump_strings(input, min_len);
    } else {
        struct bininspect_analysis state;
        bininspect_init(&state);
        status = bininspect_analyze_stream(input, &state);
        if (status == 0) {
            struct bininspect_metrics metrics;
            bininspect_compute_metrics(&state, &metrics);
            if (json_mode) {
                print_json_report(target, &state, &metrics);
            } else {
                print_human_report(&state, &metrics);
            }
        }
    }

    if (status != 0) {
        perror(target);
    }
    if (input != stdin) {
        fclose(input);
    }
    if (status != 0) {
        return 1;
    }

    return fflush(stdout) == EOF ? 1 : 0;
}
