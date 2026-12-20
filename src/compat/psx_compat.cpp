#include "psx_compat.h"

/* Parent table for the RTTI-free dynamic_cast replacement (indexed by type id). */
const int psxParentOf[] = {
    PT_NONE,                /* PT_NONE */
    PT_NONE,                /* PT_GAMEOBJECT */
    PT_GAMEOBJECT,          /* PT_MARIO */
    PT_MARIO,               /* PT_MARIOLEVELMAP */
    PT_GAMEOBJECT,          /* PT_MARIOATTACKINGZONE */
    PT_GAMEOBJECT,          /* PT_PLATFORM */
    PT_GAMEOBJECT,          /* PT_ITEM */
    PT_ITEM,                /* PT_COIN */
    PT_ITEM,                /* PT_MUSHROOM */
    PT_MUSHROOM,            /* PT_LIFEUPMUSHROOM */
    PT_ITEM,                /* PT_LEAF */
    PT_ITEM,                /* PT_BULLET */
    PT_ITEM,                /* PT_DEBRISBRICK */
    PT_ITEM,                /* PT_BREAKABLEBRICKSWITCH */
    PT_ITEM,                /* PT_RANDOMCARD */
    PT_GAMEOBJECT,          /* PT_MONSTER */
    PT_MONSTER,             /* PT_GOOMBA */
    PT_GOOMBA,              /* PT_WINDGOOMBA */
    PT_MONSTER,             /* PT_KOOPA */
    PT_KOOPA,               /* PT_WINDKOOPA */
    PT_MONSTER,             /* PT_HAMMER */
    PT_MONSTER,             /* PT_PLANT */
    PT_PLANT,               /* PT_CARNIVOROUSPLANT */
    PT_PLANT,               /* PT_PLANTSHOOTER */
    PT_GAMEOBJECT,          /* PT_BRICK */
    PT_BRICK,               /* PT_CREATABLEBRICK */
    PT_BRICK,               /* PT_QUESTIONBRICK */
    PT_CREATABLEBRICK,      /* PT_BREAKABLEBRICK */
    PT_GAMEOBJECT,          /* PT_PORTAL */
    PT_PORTAL,              /* PT_DOOR */
    PT_GAMEOBJECT,          /* PT_PIPE */
    PT_PIPE,                /* PT_ENTERABLEPIPE */
    PT_PIPE,                /* PT_OUTERABLEPIPE */
    PT_GAMEOBJECT,          /* PT_EFFECT */
    PT_GAMEOBJECT,          /* PT_HUD */
    PT_GAMEOBJECT,          /* PT_GRASS */
    PT_GAMEOBJECT,          /* PT_BLACKBACKGROUND */
    PT_GAMEOBJECT,          /* PT_INTROCONTROLPANEL */
    PT_GAMEOBJECT,          /* PT_GAMEOVERCONTROLPANEL */
    PT_NONE,                /* PT_SCENE */
    PT_SCENE,               /* PT_PLAYSCENE */
    PT_PLAYSCENE,           /* PT_INTROSCENE */
    PT_PLAYSCENE,           /* PT_LEVELMAPSCENE */
    PT_NONE,                /* PT_KEYHANDLER */
    PT_KEYHANDLER,          /* PT_SCENEKEYHANDLER */
    PT_SCENEKEYHANDLER,     /* PT_SAMPLEKEYHANDLER */
    PT_SCENEKEYHANDLER,     /* PT_INTROKEYHANDLER */
    PT_SCENEKEYHANDLER,     /* PT_LEVELMAPKEYHANDLER */
    PT_SCENEKEYHANDLER      /* PT_GAMEOVERKEYHANDLER */
};
