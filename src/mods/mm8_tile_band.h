#ifndef MM8_TILE_BAND_H
#define MM8_TILE_BAND_H

#include <stdint.h>

enum { MM8_MAP_BLOCK_COLUMNS = 32, MM8_BLOCK_TILE_COLUMNS = 16 };

/* Continue only an unbroken strip with at least two matching, non-uniform
 * cycles. A single copy, a uniform fill, or art with holes is not evidence
 * that the layer was authored to repeat. Positive block IDs are data. */
static inline int mm8_repeat_column(const uint8_t row[MM8_MAP_BLOCK_COLUMNS], int col) {
    int start = 0, end = MM8_MAP_BLOCK_COLUMNS;
    while (start < end && !row[start]) ++start;
    while (end > start && !row[end - 1]) --end;
    if (col >= start * MM8_BLOCK_TILE_COLUMNS && col < end * MM8_BLOCK_TILE_COLUMNS)
        return col;
    for (int i = start; i < end; ++i)
        if (!row[i]) return col;
    int period = 1;
    for (; period * 2 <= end - start; ++period) {
        int i = start + period;
        while (i < end && row[i] == row[i - period]) ++i;
        if (i == end) break;
    }
    if (period == 1 || period * 2 > end - start) return col;
    const int span = period * MM8_BLOCK_TILE_COLUMNS;
    const int origin = start * MM8_BLOCK_TILE_COLUMNS;
    const int phase = (col - origin) % span;
    return origin + (phase < 0 ? phase + span : phase);
}

#endif
