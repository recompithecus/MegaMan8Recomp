#include "mod_plugins.h"
#include "cpu_state.h"
#include "gpu.h"

#include <stdint.h>
#include <string.h>

#define MM8_TILE_PTR 0x1F800010u
#define MM8_TILE_A 0x801C73FCu
#define MM8_TILE_B 0x801CB3FCu
/* Packet budgets follow the 32:9 cap or the vertical limit, whichever needs
 * more packets. Integer scaling can grow both axes; reserve for the product. */
#define MM8_NATIVE_W 320
#define MM8_NATIVE_H 240
#define MM8_TILE_SIZE 16
#define MM8_MAX_COLUMNS (21u + 2u * 44u)
#define MM8_MAX_ROWS (16u + 2u * (256u / MM8_TILE_SIZE + 1u))
#define MM8_ARENA_BYTES (3u * MM8_MAX_ROWS * MM8_MAX_COLUMNS * 16u)
#define MM8_EMIT_COLUMN 0x800F99F8u
#define MM8_COLUMN_RETURN 0x800F9998u
#define MM8_PLAYER_ACTOR 0x8015E23Cu
#define MM8_LAYER0_CAMX 0x801D291Au

static uint32_t tile_arena;

static void prepare_tiles(struct CPUState* cpu, uint32_t address) {
    (void)cpu;
    (void)address;
    if ((!psx_mod_widescreen_view_x_margin() && !gpu_ws_vertical_reveal()) || !tile_arena) return;
    const uint32_t ptr = psx_mod_read_word(MM8_TILE_PTR);
    if (ptr == MM8_TILE_A) psx_mod_write_word(MM8_TILE_PTR, tile_arena);
    if (ptr == MM8_TILE_B) psx_mod_write_word(MM8_TILE_PTR, tile_arena + MM8_ARENA_BYTES);
}

static int world_scene(void) {
    return psx_mod_read_byte(MM8_PLAYER_ACTOR) != 0;
}

/* The native producer splits at 16-row map block boundaries. Visit only
 * the extra authored rows, then restore the native run's row/y cursors.
 * The original two JALs and their delay slots remain unmodified. */
static void emit_extra_rows(struct CPUState* cpu, uint32_t scratch,
                             int camera_y, int begin, int end) {
    if (begin < 0) begin = 0;
    if (end > 8192) end = 8192;
    for (int world = begin; world < end;) {
        const int row = world / MM8_TILE_SIZE;
        int count = (end - world + MM8_TILE_SIZE - 1) / MM8_TILE_SIZE;
        const int seam = MM8_TILE_SIZE - (row & (MM8_TILE_SIZE - 1));
        if (count > seam) count = seam;
        psx_mod_write_half(scratch + 6, (uint16_t)row);
        psx_mod_write_half(scratch + 10, (uint16_t)(world - camera_y));
        (void)psx_mod_call_guest(cpu, MM8_EMIT_COLUMN, MM8_COLUMN_RETURN,
                                scratch, (uint32_t)count, cpu->gpr[6], cpu->gpr[7]);
        world += MM8_TILE_SIZE * count;
    }
}

static int in_extra_column_run;
static int expand_column(struct CPUState* cpu, uint32_t address) {
    (void)address;
    const int y_margin = gpu_ws_vertical_reveal();
    if (in_extra_column_run || (!psx_mod_widescreen_view_x_margin() && !y_margin)) return 0;
    const uint32_t scratch = cpu->gpr[4];
    const int column = (int16_t)psx_mod_read_half(scratch + 4);
    if (column < 0 || column >= 512) {
        /* Direct-map indexing must not wrap into an adjacent block-map row. */
        const uint32_t rows = cpu->gpr[5];
        psx_mod_write_half(scratch + 6, psx_mod_read_half(scratch + 6) + rows);
        psx_mod_write_half(scratch + 10, psx_mod_read_half(scratch + 10) + 16u * rows);
        return 1;
    }
    if (y_margin > 0 && cpu->gpr[31] == MM8_COLUMN_RETURN) {
        const uint16_t row = psx_mod_read_half(scratch + 6);
        const uint16_t y = psx_mod_read_half(scratch + 10);
        const int camera_y = (int16_t)psx_mod_read_half(scratch + 2);
        const int native_top = camera_y + (int16_t)y;
        const int native_bottom = native_top + 16 * MM8_TILE_SIZE;
        const int want_top = (camera_y - y_margin) & ~(MM8_TILE_SIZE - 1);
        in_extra_column_run = 1;
        emit_extra_rows(cpu, scratch, camera_y, want_top, native_top);
        emit_extra_rows(cpu, scratch, camera_y, native_bottom, camera_y + MM8_NATIVE_H + y_margin);
        in_extra_column_run = 0;
        psx_mod_write_half(scratch + 6, row);
        psx_mod_write_half(scratch + 10, y);
    }
    return 0;
}

static void extend_spawn_axis(struct CPUState* cpu, int reg, int center, int margin) {
    if (!margin || (int16_t)cpu->gpr[reg] >= (int16_t)cpu->gpr[reg + 1]) return;
    /* Move a scrolling strip as a unit, or widen the room-entry scan. */
    for (int i = reg; i < reg + 2; ++i) {
        int bound = (int16_t)cpu->gpr[i];
        bound += bound < center ? -margin : margin;
        if (bound < INT16_MIN) bound = INT16_MIN;
        if (bound > INT16_MAX) bound = INT16_MAX;
        cpu->gpr[i] = (uint32_t)bound;
    }
}

static void extend_spawn_window(struct CPUState* cpu, uint32_t address) {
    (void)address;
    extend_spawn_axis(cpu, 4, (int16_t)psx_mod_read_half(MM8_LAYER0_CAMX) + MM8_NATIVE_W / 2,
                      psx_mod_widescreen_x_margin());
    extend_spawn_axis(cpu, 6, (int16_t)psx_mod_read_half(MM8_LAYER0_CAMX + 2) + MM8_NATIVE_H / 2,
                      gpu_ws_vertical_reveal());
}

static void activate(void) {
    tile_arena = psx_mod_alloc_gpu_dma_memory(2u * MM8_ARENA_BYTES, 16u);
    if (!tile_arena) return;
    /* MM8 reads its map directly; there is no guest tile ring to refill. */
    gpu_ws_bg2d_configure(0, 0, 0, 0, 0, 0, 0, 0);
    psx_mod_set_world_scene_predicate(world_scene);
    psx_mod_set_widescreen_view_anchor(1, 0);  /* centered; no camera shift */
    char hud[16];
    const int native = psx_mod_option_value("mm8.enhancement.widescreen",
        "widescreen", "hud-position", hud, sizeof hud) && strcmp(hud, "native") == 0;
    /* Both packet parities, including the weapon meter and health sprites. */
    gpu_ws_set_nw_left_hud_packet_range(native ? 0 : 0x80152900u,
                                        native ? 0 : 0x80152E78u);
    const int sharp_fit = psx_mod_option_value("mm8.enhancement.widescreen",
        "widescreen", "pixel-scale", hud, sizeof hud) && strcmp(hud, "sharp-fit") == 0;
    psx_mod_set_native_canvas_pixel_scale(sharp_fit ? PSX_MOD_NATIVE_CANVAS_SHARP_FIT
                                                  : PSX_MOD_NATIVE_CANVAS_INTEGER);
    (void)psx_mod_set_fixed_display_aspect(16u, 9u);
    /* Bound the extra cols to the allocated packet arenas. */
    (void)psx_mod_set_adaptive_display_aspect(32u, 9u);
}

PSX_MOD_CONSTRUCTOR(mm8_register_widescreen_plugin) {
    const char* id = "mm8.widescreen";
    (void)psx_mod_register_activation_plugin(id, activate);
    (void)psx_mod_register_function_entry_plugin(id, 0x800F98D8u, prepare_tiles);
    (void)psx_mod_register_function_entry_plugin(id, 0x80101C54u, extend_spawn_window);
    (void)psx_mod_register_function_filter_plugin(id, MM8_EMIT_COLUMN, expand_column);
}
