#include "gfx.h"
#include "pc98.h"
#include "planar.h"
#include <string.h>

static uint8_t g_color = 0;

uint8_t port_grcg_color(void) { return g_color; }
void port_grcg_set_color(uint8_t col) { g_color = col & 0x0F; port_grcg_set_tile_color(g_color); }

static inline void fill_byte(
    uint8_t *plane, int off, uint8_t mask, bool set
)
{
    if (set) plane[off] |= mask;
    else plane[off] &= (uint8_t)~mask;
}

void port_fill_rect(int x1, int y1, int x2, int y2, uint8_t col)
{
    if (x1 > x2) { int t = x1; x1 = x2; x2 = t; }
    if (y1 > y2) { int t = y1; y1 = y2; y2 = t; }
    if (x1 < 0) x1 = 0;
    if (y1 < 0) y1 = 0;
    if (x2 >= RES_X) x2 = RES_X - 1;
    if (y2 >= RES_Y) y2 = RES_Y - 1;
    if (x1 > x2 || y1 > y2) return;

    const bool b = (col & 0x1) != 0;
    const bool r = (col & 0x2) != 0;
    const bool g = (col & 0x4) != 0;
    const bool e = (col & 0x8) != 0;
    const uint8_t full = (b ? 0x01 : 0) | (r ? 0x02 : 0) |
                         (g ? 0x04 : 0) | (e ? 0x08 : 0);

    const int first_byte = x1 >> 3;
    const int last_byte = x2 >> 3;
    const uint8_t first_mask = (uint8_t)(0xFF >> (x1 & 7));
    const uint8_t last_mask = (uint8_t)(0xFF << (7 - (x2 & 7)));

    for (int y = y1; y <= y2; y++) {
        const int row = vram_offset_shift(0, y);
        if (first_byte == last_byte) {
            uint8_t mask = (uint8_t)(first_mask & last_mask);
            fill_byte(VRAM_PLANE_B, row + first_byte, mask, b);
            fill_byte(VRAM_PLANE_R, row + first_byte, mask, r);
            fill_byte(VRAM_PLANE_G, row + first_byte, mask, g);
            fill_byte(VRAM_PLANE_E, row + first_byte, mask, e);
            continue;
        }
        if (first_mask != 0xFF) {
            fill_byte(VRAM_PLANE_B, row + first_byte, first_mask, b);
            fill_byte(VRAM_PLANE_R, row + first_byte, first_mask, r);
            fill_byte(VRAM_PLANE_G, row + first_byte, first_mask, g);
            fill_byte(VRAM_PLANE_E, row + first_byte, first_mask, e);
        }
        const int middle_start = first_byte + (first_mask != 0xFF ? 1 : 0);
        const int middle_end = last_byte - (last_mask != 0xFF ? 1 : 0);
        const int full_count = middle_end - middle_start + 1;
        if (full_count > 0) {
            uint8_t *pb = VRAM_PLANE_B + row + middle_start;
            uint8_t *pr = VRAM_PLANE_R + row + middle_start;
            uint8_t *pg = VRAM_PLANE_G + row + middle_start;
            uint8_t *pe = VRAM_PLANE_E + row + middle_start;
            if (full == 0x0F) {
                memset(pb, 0xFF, (size_t)full_count);
                memset(pr, 0xFF, (size_t)full_count);
                memset(pg, 0xFF, (size_t)full_count);
                memset(pe, 0xFF, (size_t)full_count);
            } else if (full == 0x00) {
                memset(pb, 0x00, (size_t)full_count);
                memset(pr, 0x00, (size_t)full_count);
                memset(pg, 0x00, (size_t)full_count);
                memset(pe, 0x00, (size_t)full_count);
            } else {
                const uint8_t vb = b ? 0xFF : 0x00;
                const uint8_t vr = r ? 0xFF : 0x00;
                const uint8_t vg = g ? 0xFF : 0x00;
                const uint8_t ve = e ? 0xFF : 0x00;
                memset(pb, vb, (size_t)full_count);
                memset(pr, vr, (size_t)full_count);
                memset(pg, vg, (size_t)full_count);
                memset(pe, ve, (size_t)full_count);
            }
        }
        if (last_mask != 0xFF) {
            fill_byte(VRAM_PLANE_B, row + last_byte, last_mask, b);
            fill_byte(VRAM_PLANE_R, row + last_byte, last_mask, r);
            fill_byte(VRAM_PLANE_G, row + last_byte, last_mask, g);
            fill_byte(VRAM_PLANE_E, row + last_byte, last_mask, e);
        }
    }
}
