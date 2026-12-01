#include "../src/mods/mm8_window_placement.h"

#include <assert.h>

int main(void) {
    assert(mm8_window_left(0, 0, 0) == 0);
    assert(mm8_window_left(106, 0, 106) == 0);
    assert(mm8_window_left(106, 106, 0) == 106);
    assert(mm8_window_left(281, 0, 281) == 0);
    assert(mm8_window_left(281, 281, 0) == 281);
    assert(mm8_window_left(281, 281, 281) == 140);
    assert(mm8_window_left(281, 137, 171) == 137);
    assert(mm8_window_left(281, 171, 137) == 144);
    assert(mm8_window_left(281, 21, 6) == 148);
    assert(mm8_window_left(281, 0, 280) == 0);
    return 0;
}
