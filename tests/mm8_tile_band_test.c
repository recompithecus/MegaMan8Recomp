#include "../src/mods/mm8_tile_band.h"

#include <assert.h>

int main(void) {
    const uint8_t periodic[32] = { 0, 9, 10, 11, 9, 10, 11, 9 };
    assert(mm8_repeat_column(periodic, 0) == 48);
    assert(mm8_repeat_column(periodic, -1) == 47);
    assert(mm8_repeat_column(periodic, 128) == 32);
    assert(mm8_repeat_column(periodic, 127) == 127);
    const uint8_t finite[32] = { 0, 9, 10, 11 };
    assert(mm8_repeat_column(finite, 2) == 2);
    const uint8_t gap[32] = { 0, 9, 10, 9, 10, 0, 9, 10, 9, 10 };
    assert(mm8_repeat_column(gap, 0) == 0);
    assert(mm8_repeat_column(gap, 80) == 80);
    const uint8_t uniform[32] = { 0, 9, 9, 9, 9 };
    assert(mm8_repeat_column(uniform, 0) == 0);
    const uint8_t blank[32] = { 0 };
    assert(mm8_repeat_column(blank, -16) == -16);
}
