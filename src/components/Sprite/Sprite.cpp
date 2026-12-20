#include "Sprite.h"
#include "psx_gfx.h"
#include "psx_assets.h"

CSprite::CSprite(int id, int left, int top, int right, int bottom, LPTEXTURE tex)
{
	this->id = id;
	this->left = left;
	this->top = top;
	this->right = right;
	this->bottom = bottom;
	this->texture = tex;
	this->page = 0; this->u = 0; this->v = 0;
	this->w = right - left + 1;
	this->h = bottom - top + 1;
	this->valid = false;

	if (tex && tex->getKind() == 0 && tex->getEntry())
	{
		const PsxRectEntry* re = psx_tex_find_rect(tex->getEntry(), left, top, right, bottom);
		if (re)
		{
			page = re->page; u = re->u; v = re->v; w = re->w; h = re->h;
			valid = true;
		}
	}
}

void CSprite::Draw(float x, float y)
{
	if (!valid) return;
	int ix = (int)x;
	int iy = (int)y;
	if (x < 0.0f && (float)ix != x) ix--;
	if (y < 0.0f && (float)iy != y) iy--;
	int sx = ix - g_cam_ix - (w >> 1);
	int sy = iy - g_cam_iy - (h >> 1);
	gfx_draw_tex(page, u, v, w, h, sx, sy, 0);
}
