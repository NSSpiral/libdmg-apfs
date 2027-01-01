#include <string.h>
#include "apfs/lzbitmap_decode.h"
#include "libzbitmap.h"

#define ZBM_BAD ((size_t)-1)
static uint32_t read24(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16);
}
static uint32_t read32(const uint8_t *p) {
    return read24(p) | ((uint32_t)p[3] << 24);
}
/* The vendor decompressor ends at a zero-output chunk. Validate all
 * framing first: no trailing or truncated chunks and bounded total output. */
static int exact_frame_size(const uint8_t *src, size_t len,
                            size_t capacity, size_t *total) {
    size_t pos = 4, n = 0;
    if (len < 4 || memcmp(src, "ZBM\x09", 4)) return -1;
    while (pos < len) {
        uint32_t packed, plain;
        if (len - pos < 6) return -1;
        packed = read24(src + pos);
        plain = read24(src + pos + 3);
        if (packed < 6 || packed > len - pos || plain > 0x8000 ||
            plain > capacity - n) return -1;
        pos += packed;
        if (!plain) {
            if (packed != 6 || pos != len) return -1;
            *total = n;
            return 0;
        }
        n += plain;
    }
    return -1;
}

size_t apfs_lzbitmap_decode(uint8_t *dst, size_t capacity,
                           const uint8_t *src, size_t size) {
    size_t expected, produced = 0;
    if (!src || !size || !dst) return ZBM_BAD;
    /* The ordinary decmpfs stored-block marker has low nibble 0xf. */
    if ((src[0] & 0x0f) == 0x0f) {
        if (size - 1 > capacity) return ZBM_BAD;
        memcpy(dst, src + 1, size - 1);
        return size - 1;
    }
    if (src[0] != 0x5a || exact_frame_size(src, size, capacity, &expected))
        return ZBM_BAD;
    if (zbm_decompress(dst, capacity, src, size, &produced) != 0 ||
        produced != expected) return ZBM_BAD;
    return produced;
}

int apfs_lzbitmap_span(uint64_t count, uint64_t index, uint64_t resource_size,
                        const uint8_t pair[8], uint64_t *offset, uint32_t *length) {
    uint64_t table_end, a, b;
    if (!count || index >= count || count > UINT32_MAX / 4u - 1u)
        return -1;
    table_end = (count + 1) * 4;
    if (table_end > resource_size) return -1;
    a = read32(pair); b = read32(pair + 4);
    if (a < table_end || (index == 0 && a != table_end) ||
        b <= a || b > resource_size) return -1;
    *offset = a;
    *length = (uint32_t)(b - a);
    return 0;
}
