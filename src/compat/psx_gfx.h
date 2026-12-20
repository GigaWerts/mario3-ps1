#pragma once
#include <stdint.h>

void gfx_init();
void gfx_set_bg(int r, int g, int b);
void gfx_frame_end();

/* Draws an 8bpp textured rectangle (page,u,v,w,h) with top-left at (sx,sy). */
void gfx_draw_tex(int page, int u, int v, int w, int h, int sx, int sy, int semi);

/* Solid untextured rectangle (used for full-screen fades / overlays). */
void gfx_draw_solid(int sx, int sy, int w, int h, int r, int g, int b, int semi);

extern uint32_t g_psx_frame_id;
extern int g_cam_ix, g_cam_iy;
uint32_t gfx_frames();
uint32_t gfx_pad_state();
