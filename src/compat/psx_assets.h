#pragma once
#include <stdint.h>

#define PSX_MAX_PAGES 12

/* Binary layout shared with tools/build_assets.py (PAK2, 8bpp pages). */
struct PsxTexEntry {
    char name[64];
    int16_t width, height;
    uint16_t nrects, pad;
    uint32_t reserved;
} __attribute__((packed));

struct PsxRectEntry {
    int16_t l, t, r, b;
    uint8_t page, pad, u, v;
    uint16_t w, h;
} __attribute__((packed));

extern uint16_t psxPageTpage[PSX_MAX_PAGES];
extern uint16_t psxPageClut[PSX_MAX_PAGES];
extern int psxPackNPages;

void assets_init();
const PsxTexEntry* psx_tex_find(const char* normalized_path);
const PsxRectEntry* psx_tex_find_rect(const PsxTexEntry* e, int l, int t, int r, int b);

/* Normalizes backslashes to forward slashes. */
void psx_normpath(const char* in, char* out, int outsz);

/* Archive access used by std::ifstream. */
void* psx_asset_load(const char* normalized_name, unsigned* out_size);
bool psx_asset_exists(const char* normalized_name);
