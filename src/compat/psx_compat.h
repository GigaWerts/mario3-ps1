#pragma once
/*
 * Windows / Direct3D / DirectInput shims for the PS1 port of mario3.
 */
#include "mini_std.h"
#include <stdint.h>

#ifndef NULL
#define NULL 0
#endif

typedef uint8_t  BYTE;
typedef uint16_t WORD;
typedef uint32_t DWORD;
typedef uint32_t UINT;
typedef uint64_t ULONGLONG;
typedef int32_t  HRESULT;
typedef int      BOOL;
typedef uint8_t  BOOLEAN;
typedef int32_t  LONG;
typedef uint32_t COLORREF;
typedef void*    HWND;
typedef void*    HINSTANCE;
typedef void*    HICON;
typedef void*    LPVOID;
typedef void*    HANDLE;
typedef const char* LPCWSTR;
typedef char*    LPWSTR;
typedef wchar_t  WCHAR;
typedef intptr_t LONG_PTR;
typedef uintptr_t DWORD_PTR;

/* Direct3D / DXGI stubs (only the names referenced by headers survive). */
typedef float FLOAT;
typedef int   INT;
typedef uint32_t DXGI_FORMAT;
typedef void*  ID3D10Device;
typedef void*  IDXGISwapChain;
typedef void*  ID3D10RenderTargetView;
typedef void*  ID3D10BlendState;
typedef void*  ID3D10SamplerState;
typedef void*  ID3D10ShaderResourceView;
typedef void*  ID3D10Texture2D;
typedef void*  ID3D10Resource;
typedef void*  ID3DX10Sprite;
typedef void*  IDirectInput8;
typedef void*  IDirectInputDevice8;
struct D3D10_TEXTURE2D_DESC { UINT Width, Height; };
struct D3DX10_SPRITE { void* pTexture; float dummy; };
struct D3DXMATRIX { float m[4][4]; };
struct D3DX10_IMAGE_INFO { UINT Width, Height, Depth; };
struct D3DX10_IMAGE_LOAD_INFO { UINT Width, Height, Depth; };
struct DIDEVICEOBJECTDATA { DWORD dwOfs; DWORD dwData; };
struct DIPROPDWORD { DWORD dwData; };

#define TRUE 1
#define FALSE 0
#define DI_OK 0
#define S_OK 0
#define ZeroMemory(p, n) memset((p), 0, (n))
#define OutputDebugString(x) ((void)0)
#define UNREFERENCED_PARAMETER(x) ((void)(x))

#ifndef PSX_COMPAT_NO_WIN_RECT
struct RECT {
    int left, top, right, bottom;
};
typedef RECT WINRECT;
#endif

struct D3DXVECTOR3 {
    float x, y, z;
    D3DXVECTOR3() : x(0), y(0), z(0) {}
    D3DXVECTOR3(float a, float b, float c) : x(a), y(b), z(c) {}
};

struct D3DXCOLOR {
    float r, g, b, a;
    D3DXCOLOR() : r(0), g(0), b(0), a(1) {}
    D3DXCOLOR(float R, float G, float B, float A) : r(R), g(G), b(B), a(A) {}
};

/* Virtual key codes used by the original game's input handlers.
 * They are mapped from the PS1 pad in CGame::ProcessKeyboard(). */
enum {
    DIK_ESCAPE = 0x01, DIK_1 = 0x02, DIK_2 = 0x03, DIK_3 = 0x04, DIK_4 = 0x05,
    DIK_5 = 0x06, DIK_6 = 0x07, DIK_7 = 0x08, DIK_8 = 0x09, DIK_9 = 0x0A,
    DIK_0 = 0x0B,
    DIK_Q = 0x10, DIK_W = 0x11, DIK_E = 0x12, DIK_R = 0x13, DIK_T = 0x14,
    DIK_Y = 0x15, DIK_U = 0x16, DIK_I = 0x17, DIK_O = 0x18, DIK_P = 0x19,
    DIK_A = 0x1E, DIK_S = 0x1F, DIK_D = 0x20, DIK_F = 0x21, DIK_G = 0x22,
    DIK_H = 0x23, DIK_J = 0x24, DIK_K = 0x25, DIK_L = 0x26,
    DIK_RETURN = 0x1C, DIK_SPACE = 0x39,
    DIK_UP = 0xC8, DIK_DOWN = 0xD0, DIK_LEFT = 0xCB, DIK_RIGHT = 0xCD
};

/* Time base (frame-locked 60 Hz millisecond clock, see psx_gfx.cpp) */
uint32_t psx_millis();
static inline ULONGLONG GetTickCount64() { return (ULONGLONG)psx_millis(); }
static inline long time(long* p) { long t = (long)(psx_millis() / 1000); if (p) *p = t; return t; }
static inline void Sleep(unsigned long) {}
static inline int GetSystemMetrics(int) { return 256; }
#ifndef PSX_COMPAT_NO_WIN_RECT
static inline int GetClientRect(HWND, RECT* r) { r->left = 0; r->top = 0; r->right = 256; r->bottom = 240; return 1; }
#endif

/* ------------------------------------------------------------------ */
/* RTTI-free replacement for dynamic_cast                              */
/* ------------------------------------------------------------------ */
class PsxTyped {
public:
    virtual ~PsxTyped() {}
    virtual int GetPsxType() const { return 0; }
};

enum PsxTypeIdEnum {
    PT_NONE = 0,
    PT_GAMEOBJECT, PT_MARIO, PT_MARIOLEVELMAP, PT_MARIOATTACKINGZONE, PT_PLATFORM,
    PT_ITEM, PT_COIN, PT_MUSHROOM, PT_LIFEUPMUSHROOM, PT_LEAF, PT_BULLET,
    PT_DEBRISBRICK, PT_BREAKABLEBRICKSWITCH, PT_RANDOMCARD,
    PT_MONSTER, PT_GOOMBA, PT_WINDGOOMBA, PT_KOOPA, PT_WINDKOOPA, PT_HAMMER,
    PT_PLANT, PT_CARNIVOROUSPLANT, PT_PLANTSHOOTER,
    PT_BRICK, PT_CREATABLEBRICK, PT_QUESTIONBRICK, PT_BREAKABLEBRICK,
    PT_PORTAL, PT_DOOR, PT_PIPE, PT_ENTERABLEPIPE, PT_OUTERABLEPIPE,
    PT_EFFECT, PT_HUD, PT_GRASS, PT_BLACKBACKGROUND,
    PT_INTROCONTROLPANEL, PT_GAMEOVERCONTROLPANEL,
    PT_SCENE, PT_PLAYSCENE, PT_INTROSCENE, PT_LEVELMAPSCENE,
    PT_KEYHANDLER, PT_SCENEKEYHANDLER, PT_SAMPLEKEYHANDLER, PT_INTROKEYHANDLER,
    PT_LEVELMAPKEYHANDLER, PT_GAMEOVERKEYHANDLER
};

extern const int psxParentOf[];

#define PSX_TYPE(id) int GetPsxType() const override { return id; }

class CGameObject; class CMario; class CMarioLevelMap; class CMarioAttackingZone;
class CPlatform; class CItem; class CCoin; class CMushroom; class CLifeUpMushroom;
class CLeaf; class CBullet; class CDebrisBrick; class CBreakableBrickSwitch;
class CRandomCard; class CMonster; class CGoomba; class CWindGoomba; class CKoopa;
class CWindKoopa; class CHammer; class CPlant; class CCarnivorousPlant;
class CPlantShooter; class CBrick; class CCreatableBrick; class CQuestionBrick;
class CBreakableBrick; class CPortal; class CDoor; class CPipe; class CEnterablePipe;
class COuterablePipe; class CEffect; class CHud; class CGrass; class CBlackBackground;
class CIntroControlPanel; class GameOverControlPanel;
class CScene; class CPlayScene; class CIntroScene; class CLevelMapScene;
class CKeyEventHandler; class CSceneKeyHandler; class CSampleKeyHandler;
class CIntroKeyHandler; class CLevelMapKeyHandler; class CGameOverControlPanelKeyEventHandler;

template<class T> struct PsxTypeId;
#define PSX_TYPE_DECL(cls, id) template<> struct PsxTypeId<cls> { enum { value = id }; }
PSX_TYPE_DECL(CGameObject, PT_GAMEOBJECT);
PSX_TYPE_DECL(CMario, PT_MARIO);
PSX_TYPE_DECL(CMarioLevelMap, PT_MARIOLEVELMAP);
PSX_TYPE_DECL(CMarioAttackingZone, PT_MARIOATTACKINGZONE);
PSX_TYPE_DECL(CPlatform, PT_PLATFORM);
PSX_TYPE_DECL(CItem, PT_ITEM);
PSX_TYPE_DECL(CCoin, PT_COIN);
PSX_TYPE_DECL(CMushroom, PT_MUSHROOM);
PSX_TYPE_DECL(CLifeUpMushroom, PT_LIFEUPMUSHROOM);
PSX_TYPE_DECL(CLeaf, PT_LEAF);
PSX_TYPE_DECL(CBullet, PT_BULLET);
PSX_TYPE_DECL(CDebrisBrick, PT_DEBRISBRICK);
PSX_TYPE_DECL(CBreakableBrickSwitch, PT_BREAKABLEBRICKSWITCH);
PSX_TYPE_DECL(CRandomCard, PT_RANDOMCARD);
PSX_TYPE_DECL(CMonster, PT_MONSTER);
PSX_TYPE_DECL(CGoomba, PT_GOOMBA);
PSX_TYPE_DECL(CWindGoomba, PT_WINDGOOMBA);
PSX_TYPE_DECL(CKoopa, PT_KOOPA);
PSX_TYPE_DECL(CWindKoopa, PT_WINDKOOPA);
PSX_TYPE_DECL(CHammer, PT_HAMMER);
PSX_TYPE_DECL(CPlant, PT_PLANT);
PSX_TYPE_DECL(CCarnivorousPlant, PT_CARNIVOROUSPLANT);
PSX_TYPE_DECL(CPlantShooter, PT_PLANTSHOOTER);
PSX_TYPE_DECL(CBrick, PT_BRICK);
PSX_TYPE_DECL(CCreatableBrick, PT_CREATABLEBRICK);
PSX_TYPE_DECL(CQuestionBrick, PT_QUESTIONBRICK);
PSX_TYPE_DECL(CBreakableBrick, PT_BREAKABLEBRICK);
PSX_TYPE_DECL(CPortal, PT_PORTAL);
PSX_TYPE_DECL(CDoor, PT_DOOR);
PSX_TYPE_DECL(CPipe, PT_PIPE);
PSX_TYPE_DECL(CEnterablePipe, PT_ENTERABLEPIPE);
PSX_TYPE_DECL(COuterablePipe, PT_OUTERABLEPIPE);
PSX_TYPE_DECL(CEffect, PT_EFFECT);
PSX_TYPE_DECL(CHud, PT_HUD);
PSX_TYPE_DECL(CGrass, PT_GRASS);
PSX_TYPE_DECL(CBlackBackground, PT_BLACKBACKGROUND);
PSX_TYPE_DECL(CIntroControlPanel, PT_INTROCONTROLPANEL);
PSX_TYPE_DECL(GameOverControlPanel, PT_GAMEOVERCONTROLPANEL);
PSX_TYPE_DECL(CScene, PT_SCENE);
PSX_TYPE_DECL(CPlayScene, PT_PLAYSCENE);
PSX_TYPE_DECL(CIntroScene, PT_INTROSCENE);
PSX_TYPE_DECL(CLevelMapScene, PT_LEVELMAPSCENE);
PSX_TYPE_DECL(CKeyEventHandler, PT_KEYHANDLER);
PSX_TYPE_DECL(CSceneKeyHandler, PT_SCENEKEYHANDLER);
PSX_TYPE_DECL(CSampleKeyHandler, PT_SAMPLEKEYHANDLER);
PSX_TYPE_DECL(CIntroKeyHandler, PT_INTROKEYHANDLER);
PSX_TYPE_DECL(CLevelMapKeyHandler, PT_LEVELMAPKEYHANDLER);
PSX_TYPE_DECL(CGameOverControlPanelKeyEventHandler, PT_GAMEOVERKEYHANDLER);

template<class T> struct PsxStripPtr { typedef T type; };
template<class T> struct PsxStripPtr<T*> { typedef T type; };

template<class T>
inline T psx_dcast(PsxTyped* p) {
    typedef typename PsxStripPtr<T>::type C;
    int want = PsxTypeId<C>::value;
    for (int t = p ? p->GetPsxType() : 0; t; t = psxParentOf[t]) {
        if (t == want) return static_cast<T>(p);
    }
    return (T)0;
}
#define dynamic_cast psx_dcast
