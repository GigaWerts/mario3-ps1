#include <Windows.h>

#include "debug.h"
#include "Game.h"
#include "Textures.h"

CTextures* CTextures::__instance = nullptr;

CTextures* CTextures::GetInstance()
{
	if (__instance == nullptr) __instance = new CTextures();
	return __instance;
}

void CTextures::Add(int id, LPCWSTR filePath)
{
	if (id == -100) { textures[id] = new CTexture(1, 1, nullptr, 2); return; }
	if (id == -99) { textures[id] = new CTexture(256, 240, nullptr, 1); return; }
	char norm[160];
	psx_normpath(filePath, norm, sizeof(norm));
	const PsxTexEntry* e = psx_tex_find(norm);
	if (e) textures[id] = new CTexture(e->width, e->height, e, 0);
	else textures[id] = new CTexture(1, 1, nullptr, 0);
}

LPTEXTURE CTextures::Get(unsigned int i)
{
	LPTEXTURE t = textures[i];
	if (t == nullptr)
		DebugOut(L"[ERROR] Texture Id %d not found !\n", i);

	return t;
}

void CTextures::Clear()
{
	for (auto x : textures)
	{
		LPTEXTURE tex = x.second;
		if (tex != nullptr) delete tex;
	}

	textures.clear();
}
