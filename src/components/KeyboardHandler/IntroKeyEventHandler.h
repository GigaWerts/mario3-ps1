#pragma once

#include "components/Scene/Scene.h"

class CIntroKeyHandler : public CSceneKeyHandler
{
	PSX_TYPE(PT_INTROKEYHANDLER);

public:
	virtual void KeyState(BYTE* states);
	virtual void OnKeyDown(int KeyCode);
	virtual void OnKeyUp(int KeyCode);
	CIntroKeyHandler(LPSCENE s) :CSceneKeyHandler(s) {};
};