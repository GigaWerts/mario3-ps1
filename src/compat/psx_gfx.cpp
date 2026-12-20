#define PSX_COMPAT_NO_WIN_RECT 1
#include "psx_gfx.h"
#include "psx_assets.h"
#include "psx_compat.h"
#include <psxgpu.h>
#include <psxetc.h>
#include <psxapi.h>
#include <psxpad.h>

#define SCREEN_XRES 256
#define SCREEN_YRES 240
#define OT_LEN      900
#define PKT_SIZE    36864

static DISPENV disp[2];
static DRAWENV draw[2];
static uint32_t ot[2][OT_LEN] __attribute__((aligned(4)));
static uint8_t pktbuf[2][PKT_SIZE] __attribute__((aligned(4)));
static int db = 0;
static uint8_t* pkt;
static int draw_count = 0;
static uint32_t frame_count = 0;
static uint32_t g_ms = 0;
static uint8_t pad_buff[2][34];
static int bg_r = 0, bg_g = 0, bg_b = 0;

void gfx_init() {
    ResetGraph(0);
    SetDefDispEnv(&disp[0], 0, 0, SCREEN_XRES, SCREEN_YRES);
    SetDefDispEnv(&disp[1], 0, SCREEN_YRES, SCREEN_XRES, SCREEN_YRES);
    SetDefDrawEnv(&draw[0], 0, SCREEN_YRES, SCREEN_XRES, SCREEN_YRES);
    SetDefDrawEnv(&draw[1], 0, 0, SCREEN_XRES, SCREEN_YRES);
    for (int i = 0; i < 2; i++) {
        setRGB0(&draw[i], 0, 0, 0);
        draw[i].isbg = 1;
        draw[i].dtd = 0;
    }
    db = 0;
    pkt = pktbuf[0];
    draw_count = 0;
    frame_count = 0;
    ClearOTagR(ot[0], OT_LEN);
    ClearOTagR(ot[1], OT_LEN);
    PutDispEnv(&disp[0]);
    PutDrawEnv(&draw[0]);
    SetDispMask(1);

    InitPAD(&pad_buff[0][0], 34, &pad_buff[1][0], 34);
    StartPAD();
    ChangeClearPAD(0);
}

void gfx_set_bg(int r, int g, int b) {
    if (r < 0) r = 0; if (r > 255) r = 255;
    if (g < 0) g = 0; if (g > 255) g = 255;
    if (b < 0) b = 0; if (b > 255) b = 255;
    bg_r = r; bg_g = g; bg_b = b;
}

uint32_t g_psx_frame_id = 0;
int g_cam_ix = 0, g_cam_iy = 0;
uint32_t gfx_frames() { return frame_count; }

uint32_t psx_millis() {
    /* 60 Hz frame-locked clock; updated once per frame in gfx_frame_end() */
    return g_ms;
}

void gfx_frame_end() {
    DrawSync(0);
    VSync(0);
    setRGB0(&draw[db], bg_r, bg_g, bg_b);
    PutDispEnv(&disp[db]);
    PutDrawEnv(&draw[db]);
    DrawOTag(ot[db] + (OT_LEN - 1));
    db ^= 1;
    ClearOTagR(ot[db], OT_LEN);
    pkt = pktbuf[db];
    draw_count = 0;
    frame_count++;
    g_psx_frame_id++;
    g_ms = (uint32_t)(((uint64_t)frame_count * 1000ULL) / 60ULL);
}

uint32_t gfx_pad_state() {
    PADTYPE* pad = (PADTYPE*)pad_buff[0];
    if (pad->stat != 0) return 0;
    if (pad->type != 0x4 && pad->type != 0x5 && pad->type != 0x7) return 0;
    return (uint32_t)((~pad->btn) & 0xFFFF);
}

static inline int clamp_coord(int v) {
    if (v < -1024) return -1024;
    if (v > 1023) return 1023;
    return v;
}

void gfx_draw_tex(int page, int u, int v, int w, int h, int sx, int sy, int semi) {
    if (page < 0 || page >= psxPackNPages) return;
    if (w <= 0 || h <= 0) return;
    if (sx >= SCREEN_XRES || sy >= SCREEN_YRES || sx + w <= 0 || sy + h <= 0) return;
    if (draw_count >= 820) return;
    POLY_FT4* p = (POLY_FT4*)pkt;
    pkt += sizeof(POLY_FT4);
    setPolyFT4(p);
    setSemiTrans(p, semi ? 1 : 0);
    setRGB0(p, 128, 128, 128);
    p->clut = psxPageClut[page];
    p->tpage = psxPageTpage[page];
    uint8_t u0 = (uint8_t)u, v0 = (uint8_t)v;
    uint8_t u1 = (uint8_t)(u + w), v1 = (uint8_t)(v + h);
    p->u0 = u0; p->v0 = v0;
    p->u1 = u1; p->v1 = v0;
    p->u2 = u0; p->v2 = v1;
    p->u3 = u1; p->v3 = v1;
    setXY4(p,
           clamp_coord(sx), clamp_coord(sy),
           clamp_coord(sx + w), clamp_coord(sy),
           clamp_coord(sx), clamp_coord(sy + h),
           clamp_coord(sx + w), clamp_coord(sy + h));
    addPrim(&ot[db][OT_LEN - 1 - draw_count], p);
    draw_count++;
}

void gfx_draw_solid(int sx, int sy, int w, int h, int r, int g, int b, int semi) {
    if (w <= 0 || h <= 0) return;
    if (sx >= SCREEN_XRES || sy >= SCREEN_YRES || sx + w <= 0 || sy + h <= 0) return;
    if (draw_count >= 820) return;
    POLY_F4* p = (POLY_F4*)pkt;
    pkt += sizeof(POLY_F4);
    setPolyF4(p);
    setSemiTrans(p, semi ? 1 : 0);
    setRGB0(p, r, g, b);
    setXY4(p,
           clamp_coord(sx), clamp_coord(sy),
           clamp_coord(sx + w), clamp_coord(sy),
           clamp_coord(sx), clamp_coord(sy + h),
           clamp_coord(sx + w), clamp_coord(sy + h));
    addPrim(&ot[db][OT_LEN - 1 - draw_count], p);
    draw_count++;
}
