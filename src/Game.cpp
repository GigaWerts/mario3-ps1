#include <fstream>

#include <psxpad.h>
#include "psx_gfx.h"
#include "Game.h"
#include "debug.h"
#include "utils/Utils.h"

#include "components/Texture/Textures.h"
#include "components/Animation/Animations.h"
#include "components/Sprite/Sprites.h"

// scenes
#include "scenes/PlayScene.h"
#include "scenes/LevelMapScene.h"
#include "scenes/IntroScene.h"

#include "configs/core/SceneIds.h"
#include "objects/materials/EffectManager.h"

CGame* CGame::__instance = nullptr;

void CGame::Init(HWND hWnd, HINSTANCE hInstance)
{
	(void)hWnd; (void)hInstance;
	backBufferWidth = 256;
	backBufferHeight = 240;
	memset(keyStates, 0, sizeof(keyStates));
	prevPadMask = 0;
	DebugOut(L"[INFO] CGame::Init (PS1)\n");
}

void CGame::Draw(float x, float y, LPTEXTURE tex, RECT* rect, float alpha, int sprite_width, int sprite_height)
{
	if (tex == nullptr) return;

	int kind = tex->getKind();
	if (kind == 2) return; /* debug bounding box texture */

	int spriteWidth = sprite_width;
	int spriteHeight = sprite_height;
	if (spriteWidth == 0)
		spriteWidth = rect ? (rect->right - rect->left + 1) : tex->getWidth();
	if (spriteHeight == 0)
		spriteHeight = rect ? (rect->bottom - rect->top + 1) : tex->getHeight();

	if (kind == 1)
	{
		if (alpha < 0.20f) return;
		int sx = (int)floor(x) - spriteWidth / 2;
		int sy = (int)floor(y) - spriteHeight / 2;
		int semi = (alpha < 0.85f) ? 1 : 0;
		gfx_draw_solid(sx, sy, spriteWidth, spriteHeight, 0, 0, 0, semi);
		return;
	}

	if (tex->getEntry() && rect)
	{
		const PsxRectEntry* re = psx_tex_find_rect(tex->getEntry(), rect->left, rect->top, rect->right, rect->bottom);
		if (!re) return;
		int sx = (int)floor(x) - re->w / 2;
		int sy = (int)floor(y) - re->h / 2;
		int semi = (alpha < 0.85f) ? 1 : 0;
		gfx_draw_tex(re->page, re->u, re->v, re->w, re->h, sx, sy, semi);
	}
}

LPTEXTURE CGame::LoadTexture(LPCWSTR texturePath)
{
	char norm[160];
	psx_normpath(texturePath, norm, sizeof(norm));
	const PsxTexEntry* e = psx_tex_find(norm);
	if (!e)
	{
		DebugOut(L"[ERROR] Failed to find texture %s\n", norm);
		return new CTexture(1, 1, nullptr, 0);
	}
	return new CTexture(e->width, e->height, e, 0);
}

int CGame::IsKeyDown(int KeyCode)
{
	return (keyStates[KeyCode] & 0x80) > 0;
}

void CGame::InitKeyboard()
{
	memset(keyStates, 0, sizeof(keyStates));
	prevPadMask = 0;
}

void CGame::ProcessKeyboard()
{
	static const struct { uint32_t bit; int key; } padMap[] = {
		{ PAD_LEFT,   DIK_LEFT  },
		{ PAD_RIGHT,  DIK_RIGHT },
		{ PAD_UP,     DIK_UP    },
		{ PAD_DOWN,   DIK_DOWN  },
		{ PAD_CROSS,  DIK_S     },
		{ PAD_SQUARE, DIK_A     },
		{ PAD_CIRCLE, DIK_A     },
		{ PAD_START,  DIK_W     },
		{ PAD_SELECT, DIK_ESCAPE },
		{ PAD_L2,     DIK_1     },
		{ PAD_R2,     DIK_2     },
		{ PAD_L1,     DIK_3     },
		{ PAD_R1,     DIK_4     },
		{ PAD_L3,     DIK_7     },
		{ PAD_R3,     DIK_8     },
	};
	const int nMap = (int)(sizeof(padMap) / sizeof(padMap[0]));

	uint32_t pad = gfx_pad_state();
	uint32_t changed = pad ^ prevPadMask;

	for (int i = 0; i < nMap; i++)
	{
		if (pad & padMap[i].bit) keyStates[padMap[i].key] |= 0x80;
		else keyStates[padMap[i].key] &= ~0x80;
	}

	for (int i = 0; i < nMap; i++)
	{
		if (changed & padMap[i].bit)
		{
			if (pad & padMap[i].bit) { if (keyHandler) keyHandler->OnKeyDown(padMap[i].key); }
			else { if (keyHandler) keyHandler->OnKeyUp(padMap[i].key); }
		}
	}

	if (keyHandler) keyHandler->KeyState((BYTE*)&keyStates);
	prevPadMask = pad;
}

#define MAX_GAME_LINE 1024
#define GAME_FILE_SECTION_UNKNOWN -1
#define GAME_FILE_SECTION_SETTINGS 1
#define GAME_FILE_SECTION_SCENES 2
#define GAME_FILE_SECTION_TEXTURES 3

void CGame::_ParseSection_SETTINGS(string line)
{
	vector<string> tokens = split(line);

	if (tokens.size() < 2) return;
	if (tokens[0] == "start")
		next_scene = atoi(tokens[1].c_str());
	else
		DebugOut(L"[ERROR] Unknown game setting: %s\n", ToWSTR(tokens[0]).c_str());
}

void CGame::_ParseSection_SCENES(string line)
{
	vector<string> tokens = split(line);

	if (tokens.size() < 2) return;
	int id = atoi(tokens[0].c_str());
	LPCWSTR path = ToLPCWSTR(tokens[1]);
	LPSCENE scene = nullptr;
	switch (id)
	{
	case ID_LEVEL_MAP_SCENE:
		scene = new CLevelMapScene(id, path);
		break;
	case ID_INTRO_SCENE:
		scene = new CIntroScene(id, path);
		break;
	default:
		scene = new CPlayScene(id, path);
		break;
	}
	scenes[id] = scene;
}

void CGame::_ParseSection_TEXTURES(string line)
{
	vector<string> tokens = split(line);

	if (tokens.size() < 2) return;

	int texID = atoi(tokens[0].c_str());
	wstring path = ToWSTR(tokens[1]);

	CTextures::GetInstance()->Add(texID, path.c_str());
}

void CGame::Load(LPCWSTR gameFile)
{
	DebugOut(L"[INFO] Start loading game file : %s\n", gameFile);

	ifstream f;
	f.open(gameFile);
	char str[MAX_GAME_LINE];

	int section = GAME_FILE_SECTION_UNKNOWN;

	while (f.getline(str, MAX_GAME_LINE))
	{
		string line(str);

		if (line[0] == '#' || line[0] == '/') continue;

		if (line == "[SETTINGS]") { section = GAME_FILE_SECTION_SETTINGS; continue; }
		if (line == "[TEXTURES]") { section = GAME_FILE_SECTION_TEXTURES; continue; }
		if (line == "[SCENES]") { section = GAME_FILE_SECTION_SCENES; continue; }
		if (line[0] == '[')
		{
			section = GAME_FILE_SECTION_UNKNOWN;
			continue;
		}

		switch (section)
		{
		case GAME_FILE_SECTION_SETTINGS: _ParseSection_SETTINGS(line); break;
		case GAME_FILE_SECTION_SCENES: _ParseSection_SCENES(line); break;
		case GAME_FILE_SECTION_TEXTURES: _ParseSection_TEXTURES(line); break;
		}
	}
	f.close();

	DebugOut(L"[INFO] Loading game file : %s has been loaded successfully\n", gameFile);

	SwitchScene();
}

void CGame::SwitchScene()
{
	if (next_scene == current_scene) return;

	auto it = scenes.find(next_scene);
	if (it == scenes.end()) return;
	LPSCENE s = it->second;
	if (s == nullptr) return;

	is_in_transition_scene = TRUE;

	if (GetTickCount64() - switch_scene_time_start > (ULONGLONG)switch_scene_waiting_time)
	{
		if (current_scene != INT_MIN)
		{
			LPSCENE cur = scenes[current_scene];
			if (cur) cur->Unload();
			CSprites::GetInstance()->Clear();
			CAnimations::GetInstance()->Clear();
		}

		current_scene = next_scene;
		this->SetKeyHandler(s->GetKeyEventHandler());
		s->Load();
		switch_scene_time_start = 0;
		switch_scene_waiting_time = SCENE_SWITCH_WAITING_TIME;
		is_in_transition_scene = FALSE;
	}
}

void CGame::InitiateSwitchScene(int scene_id)
{
	if (next_scene != scene_id)
	{
		next_scene = scene_id;
		switch_scene_time_start = GetTickCount64();
		CEffectManager::GennerateChangeScene();
	}
}

CGame::~CGame()
{
}

float CGame::GetScaleFactor()
{
	return 1.0f;
}

CGame* CGame::GetInstance()
{
	if (__instance == nullptr)
		__instance = new CGame();
	return __instance;
}
