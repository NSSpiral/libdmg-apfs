#ifndef APFS_LZBITMAP_DECODE_H
#define APFS_LZBITMAP_DECODE_H
#include <stddef.h>
#include <stdint.h>
/* Ordinary unencrypted LZBITMAP data only; returns (size_t)-1 on error. */
size_t apfs_lzbitmap_decode(uint8_t *dst, size_t capacity,
                             const uint8_t *src, size_t size);
/* Validate adjacent offsets in an ordinary type-14 resource fork. */
int apfs_lzbitmap_span(uint64_t count, uint64_t index, uint64_t resource_size,
                       const uint8_t pair[8], uint64_t *offset, uint32_t *length);
#endif
