#pragma once

#include "psx_compat.h"
#include "psx_assets.h"

/*
 * PS1 texture handle: points to the packed texture table entry.  Special
 * textures (ID_TEX_BBOX / ID_TEX_BBOX_BLACK) use kind 2 / 1.
 */
class CTexture
{
protected:
	int _width;
	int _height;
	const PsxTexEntry* _entry;
	int _kind;
public:
	CTexture() { _width = 1; _height = 1; _entry = nullptr; _kind = 0; }
	CTexture(int w, int h, const PsxTexEntry* e, int kind = 0) {
		_width = w; _height = h; _entry = e; _kind = kind;
	}
	int getWidth() { return _width; }
	int getHeight() { return _height; }
	const PsxTexEntry* getEntry() { return _entry; }
	int getKind() { return _kind; }
	~CTexture() {}
};

typedef CTexture* LPTEXTURE;
