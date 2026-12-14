#ifndef BININSPECT_H
#define BININSPECT_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

enum {
    BININSPECT_PREVIEW_SIZE = 64,
    BININSPECT_BYTE_VALUES = 256,
    BININSPECT_CHUNK_SIZE = 8192
};

/**
 * Streaming analysis state for a byte stream.
 * Maintains O(1) memory regardless of total input size.
 */
struct bininspect_analysis {
    uintmax_t size;
    uintmax_t frequencies[BININSPECT_BYTE_VALUES];
    unsigned char preview[BININSPECT_PREVIEW_SIZE];
    size_t preview_size;
    uint32_t crc32;
    uint64_t fnv1a64;
    uintmax_t printable_ascii;
    uintmax_t nul_bytes;
};

/**
 * Derived summary metrics computed from a completed analysis.
 */
struct bininspect_metrics {
    unsigned int distinct_bytes;
    double entropy;
    double ascii_ratio;
    const char *signature;
    const char *classification;
};

/**
 * Initialize an analysis state before feeding chunks.
 */
void bininspect_init(struct bininspect_analysis *state);

/**
 * Feed a memory chunk into the analysis state.
 * Returns 0 on success, or -1 (with errno = EINVAL/EOVERFLOW) on error.
 */
int bininspect_feed(struct bininspect_analysis *state, const void *data, size_t len);

/**
 * Stream an open FILE* into the analysis state in fixed-size chunks.
 * Returns 0 on success, or -1 on I/O or overflow error.
 */
int bininspect_analyze_stream(FILE *input, struct bininspect_analysis *state);

/**
 * Finalize and return the IEEE 802.3 CRC-32 checksum.
 */
uint32_t bininspect_crc32(const struct bininspect_analysis *state);

/**
 * Identify the stream format from magic bytes or text heuristics.
 */
const char *bininspect_identify(const struct bininspect_analysis *state);

/**
 * Compute Shannon entropy, distinct byte count, ASCII ratio, and classification.
 */
void bininspect_compute_metrics(const struct bininspect_analysis *state,
                                struct bininspect_metrics *metrics);

#endif /* BININSPECT_H */
