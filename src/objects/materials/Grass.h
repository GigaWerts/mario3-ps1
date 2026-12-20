#pragma once
#include "objects/GameObject.h"

class CGrass : public CGameObject
{
	PSX_TYPE(PT_GRASS);

public:
	CGrass(float x, float y) : CGameObject(x, y) {}
	void Render();
	void Update(DWORD dt);
	void GetBoundingBox(float& l, float& t, float& r, float& b);
	int IsBlocking() { return 1; }
	int IsCollidable() { return 0; }
};
