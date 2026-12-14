#include "bininspect.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void test_empty_input(void)
{
    struct bininspect_analysis state;
    struct bininspect_metrics metrics;

    bininspect_init(&state);
    bininspect_compute_metrics(&state, &metrics);

    assert(state.size == 0);
    assert(metrics.distinct_bytes == 0);
    assert(fabs(metrics.entropy) < 1e-9);
    assert(strcmp(metrics.signature, "empty") == 0);
    assert(strcmp(metrics.classification, "empty") == 0);
    assert(bininspect_crc32(&state) == 0x00000000U);
}

static void test_crc32_standard_vector(void)
{
    struct bininspect_analysis state;
    const char *vector = "123456789";

    bininspect_init(&state);
    assert(bininspect_feed(&state, vector, strlen(vector)) == 0);
    assert(bininspect_crc32(&state) == 0xCBF43926U);
    assert(state.size == 9);
}

static void test_chunked_equals_single_shot(void)
{
    const unsigned char payload[] = "Hello, binary world!\x00\x01\x02\xfe\xff";
    struct bininspect_analysis single;
    struct bininspect_analysis chunked;
    struct bininspect_metrics m1;
    struct bininspect_metrics m2;

    bininspect_init(&single);
    assert(bininspect_feed(&single, payload, sizeof payload) == 0);
    bininspect_compute_metrics(&single, &m1);

    bininspect_init(&chunked);
    for (size_t i = 0; i < sizeof payload; i += 3) {
        size_t chunk = (sizeof payload - i) < 3 ? (sizeof payload - i) : 3;
        assert(bininspect_feed(&chunked, payload + i, chunk) == 0);
    }
    bininspect_compute_metrics(&chunked, &m2);

    assert(single.size == chunked.size);
    assert(single.fnv1a64 == chunked.fnv1a64);
    assert(bininspect_crc32(&single) == bininspect_crc32(&chunked));
    assert(m1.distinct_bytes == m2.distinct_bytes);
    assert(fabs(m1.entropy - m2.entropy) < 1e-12);
    assert(strcmp(m1.signature, m2.signature) == 0);
}

static void test_entropy_bounds(void)
{
    struct bininspect_analysis uniform;
    struct bininspect_metrics m_uniform;
    unsigned char all_bytes[256];

    for (size_t i = 0; i < 256; ++i) {
        all_bytes[i] = (unsigned char)i;
    }

    bininspect_init(&uniform);
    assert(bininspect_feed(&uniform, all_bytes, sizeof all_bytes) == 0);
    bininspect_compute_metrics(&uniform, &m_uniform);
    assert(m_uniform.distinct_bytes == 256);
    assert(fabs(m_uniform.entropy - 8.0) < 1e-9);
    assert(strcmp(m_uniform.classification, "compressed/encrypted") == 0);

    struct bininspect_analysis constant;
    struct bininspect_metrics m_const;
    unsigned char zeros[128] = {0};

    bininspect_init(&constant);
    assert(bininspect_feed(&constant, zeros, sizeof zeros) == 0);
    bininspect_compute_metrics(&constant, &m_const);
    assert(m_const.distinct_bytes == 1);
    assert(fabs(m_const.entropy) < 1e-9);
    assert(strcmp(m_const.classification, "low-entropy/sparse") == 0);
}

static void test_signatures(void)
{
    struct {
        const char *expected;
        unsigned char bytes[16];
        size_t len;
    } cases[] = {
        {"PNG", {0x89, 'P', 'N', 'G', 0x0d, 0x0a, 0x1a, 0x0a}, 8},
        {"JPEG", {0xff, 0xd8, 0xff, 0xe0}, 4},
        {"GIF", {'G', 'I', 'F', '8', '9', 'a'}, 6},
        {"WebP", {'R', 'I', 'F', 'F', 0, 0, 0, 0, 'W', 'E', 'B', 'P'}, 12},
        {"ELF64-LE", {0x7f, 'E', 'L', 'F', 2, 1, 1, 0}, 8},
        {"ELF32-BE", {0x7f, 'E', 'L', 'F', 1, 2, 1, 0}, 8},
        {"PE/DOS", {'M', 'Z', 0x90, 0x00}, 4},
        {"PDF", {'%', 'P', 'D', 'F', '-', '1', '.', '7'}, 8},
        {"ZIP", {'P', 'K', 0x03, 0x04}, 4},
        {"gzip", {0x1f, 0x8b, 0x08, 0x00}, 4},
        {"SQLite3", {'S', 'Q', 'L', 'i', 't', 'e', ' ', 'f', 'o', 'r', 'm', 'a', 't', ' ', '3', 0x00}, 16},
        {"WASM", {0x00, 'a', 's', 'm', 0x01, 0x00, 0x00, 0x00}, 8},
        {"ASCII text", {'H', 'e', 'l', 'l', 'o', '\n'}, 6},
    };

    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        struct bininspect_analysis state;
        bininspect_init(&state);
        assert(bininspect_feed(&state, cases[i].bytes, cases[i].len) == 0);
        assert(strcmp(bininspect_identify(&state), cases[i].expected) == 0);
    }
}

int main(void)
{
    test_empty_input();
    test_crc32_standard_vector();
    test_chunked_equals_single_shot();
    test_entropy_bounds();
    test_signatures();

    puts("All C unit tests passed.");
    return 0;
}
