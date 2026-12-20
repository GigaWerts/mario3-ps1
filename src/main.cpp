#include "psx_compat.h"
#include "psx_gfx.h"
#include "psx_assets.h"
#include "Game.h"
#include "configs/All.h"
#include "debug.h"

int main(int argc, const char** argv)
{
	(void)argc; (void)argv;

	gfx_init();
	assets_init();

	CGame* game = CGame::GetInstance();
	game->Init(nullptr, nullptr);
	game->InitKeyboard();
	game->Load("src/settings/game-mario.txt");

	uint32_t last = psx_millis();
	for (;;)
	{
		game->ProcessKeyboard();
		uint32_t now = psx_millis();
		DWORD dt = now - last;
		last = now;
		if (dt == 0) dt = 16;
		if (dt > 100) dt = 100;

		D3DXCOLOR bg = game->GetBackgroundColor();
		gfx_set_bg((int)(bg.r * 255.0f + 0.5f), (int)(bg.g * 255.0f + 0.5f), (int)(bg.b * 255.0f + 0.5f));

		LPSCENE scene = game->GetCurrentScene();
		if (scene)
		{
			if (!game->IsPaused()) scene->Update(dt);
			scene->Render();
		}
		game->RenderPause();

		gfx_frame_end();
		game->SwitchScene();
	}
	return 0;
}
