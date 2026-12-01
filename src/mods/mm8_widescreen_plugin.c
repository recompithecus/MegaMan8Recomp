#include "mod_plugins.h"
#include "cpu_state.h"
#include "gpu.h"

#include <stdint.h>

#define MM8_TILE_PTR 0x1F800010u
#define MM8_TILE_A 0x801C73FCu
#define MM8_TILE_B 0x801CB3FCu
/* Three planes, 16 rows, 21 native + 44 columns per side, 16 bytes/packet. */
#define MM8_ARENA_BYTES (3u * 16u * (21u + 2u * 44u) * 16u)
#define MM8_PLAYER_ACTOR 0x8015E23Cu
#define MM8_LAYER0_CAMX 0x801D291Au

static uint32_t tile_arena;

static void prepare_tiles(struct CPUState* cpu, uint32_t address) {
    (void)cpu;
    (void)address;
    if (psx_mod_widescreen_view_x_margin() <= 0 || !tile_arena) return;
    const uint32_t ptr = psx_mod_read_word(MM8_TILE_PTR);
    if (ptr == MM8_TILE_A) psx_mod_write_word(MM8_TILE_PTR, tile_arena);
    if (ptr == MM8_TILE_B) psx_mod_write_word(MM8_TILE_PTR, tile_arena + MM8_ARENA_BYTES);
}

static int world_scene(void) {
    return psx_mod_read_byte(MM8_PLAYER_ACTOR) != 0;
}

/* Direct-map indexing must not wrap onto the adjacent block-map row. This
 * call has no result register: an empty run only advances the row cursors. */
static int skip_outside_map(struct CPUState* cpu, uint32_t address) {
    (void)address;
    if (psx_mod_widescreen_view_x_margin() <= 0) return 0;
    const uint32_t scratch = cpu->gpr[4];
    const int column = (int16_t)psx_mod_read_half(scratch + 4);
    if (column >= 0 && column < 512) return 0;
    const uint32_t rows = cpu->gpr[5];
    psx_mod_write_half(scratch + 6, psx_mod_read_half(scratch + 6) + rows);
    psx_mod_write_half(scratch + 10, psx_mod_read_half(scratch + 10) + 16u * rows);
    return 1;
}

static void extend_spawn_window(struct CPUState* cpu, uint32_t address) {
    (void)address;
    const int margin = psx_mod_widescreen_x_margin();
    const int center = (int16_t)psx_mod_read_half(MM8_LAYER0_CAMX) + 160;
    if (!margin || (int16_t)cpu->gpr[4] >= (int16_t)cpu->gpr[5]) return;
    /* Move a scrolling strip as a unit, or widen the room-entry scan. */
    for (int reg = 4; reg <= 5; ++reg) {
        int bound = (int16_t)cpu->gpr[reg];
        bound += bound < center ? -margin : margin;
        if (bound < INT16_MIN) bound = INT16_MIN;
        if (bound > INT16_MAX) bound = INT16_MAX;
        cpu->gpr[reg] = (uint32_t)bound;
    }
}

static void activate(void) {
    tile_arena = psx_mod_alloc_gpu_dma_memory(2u * MM8_ARENA_BYTES, 16u);
    if (!tile_arena) return;
    /* MM8 reads its map directly; there is no guest tile ring to refill. */
    gpu_ws_bg2d_configure(0, 0, 0, 0, 0, 0, 0, 0);
    psx_mod_set_world_scene_predicate(world_scene);
    psx_mod_set_widescreen_view_anchor(1, 0);
    (void)psx_mod_set_fixed_display_aspect(16u, 9u);
    /* Bound the extra cols to the allocated packet arenas. */
    (void)psx_mod_set_adaptive_display_aspect(32u, 9u);
}

PSX_MOD_CONSTRUCTOR(mm8_register_widescreen_plugin) {
    const char* id = "mm8.widescreen";
    (void)psx_mod_register_activation_plugin(id, activate);
    (void)psx_mod_register_function_entry_plugin(id, 0x800F98D8u, prepare_tiles);
    (void)psx_mod_register_function_entry_plugin(id, 0x80101C54u, extend_spawn_window);
    (void)psx_mod_register_function_filter_plugin(id, 0x800F99F8u, skip_outside_map);
}
