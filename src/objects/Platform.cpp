#include "Platform.h"
#include "psx_gfx.h"

#include "components/Sprite/Sprite.h"
#include "components/Sprite/Sprites.h"

#include "components/Texture/Textures.h"
#include "configs/GameObject.h"
#include <debug.h>

int CPlatform::IsDirectionColliable(float nx, float ny)
{
	if (isColliableAllDirection > 0)
		return 1;

	if (nx == 0 && ny == -1) return 1;
	else return 0;
}

void CPlatform::RenderBoundingBox()
{
	D3DXVECTOR3 p(x, y, 0);
	RECT rect;

	LPTEXTURE bbox = CTextures::GetInstance()->Get(ID_TEX_BBOX);

	float l, t, r, b;

	GetBoundingBox(l, t, r, b);
	rect.left = 0;
	rect.top = 0;
	rect.right = (int)r - (int)l;
	rect.bottom = (int)b - (int)t;

	float cx, cy;
	CGame::GetInstance()->GetCamPos(cx, cy);

	float xx = x - this->cellWidth / 2 + rect.right / 2;
	CGame::GetInstance()->Draw(xx - cx, y - cy, bbox, nullptr, TRANSPARENT_COLOR, rect.right - 1, rect.bottom - 1);
}

void CPlatform::Render()
{
	if (this->length <= 0) return;
	int cw = (int)cellWidth;
	int x0 = (int)(x - cellWidth / 2.0f);
	int x1 = x0 + cw * length;
	if (x1 < g_cam_ix || x0 > g_cam_ix + 256) return;
	if ((int)y < g_cam_iy - 32 || (int)y > g_cam_iy + 272) return;
	CSprites* s = CSprites::GetInstance();
	for (int i = 0; i < length; i++)
	{
		int sx = x0 + i * cw;
		if (sx + cw < g_cam_ix || sx > g_cam_ix + 256) continue;
		float xx = x + i * cellWidth;
		int id = (i == 0) ? spriteIdBegin : ((i == length - 1) ? spriteIdEnd : spriteIdMiddle);
		LPSPRITE sp = s->Get(id);
		if (sp) sp->Draw(xx, y);
	}
}

void CPlatform::GetBoundingBox(float& l, float& t, float& r, float& b)
{
	l = x - this->cellWidth / 2;;
	t = y - this->cellHeight / 2;
	r = l + this->cellWidth * this->length;
	b = t + this->cellHeight;
}