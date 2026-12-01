#ifndef MM8_WINDOW_PLACEMENT_H
#define MM8_WINDOW_PLACEMENT_H

/* Smart's feasible interval, without a fixed 426-pixel canvas. If the map
 * is shorter than the canvas, divide the unavoidable void between the sides. */
static inline int mm8_window_left(int extra, int left_map, int right_map) {
    if (left_map + right_map < extra)
        return left_map + (extra - left_map - right_map) / 2;
    const int lo = extra - right_map;
    const int center = extra / 2;
    return center < lo ? lo : center > left_map ? left_map : center;
}

#endif
