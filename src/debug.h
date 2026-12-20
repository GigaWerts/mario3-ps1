#pragma once
#include "psx_compat.h"

#define _W(x)  __W(x)
#define __W(x)  L##x

static inline void DebugOut(const wchar_t* fmt, ...) { (void)fmt; }
static inline void DebugOut(const char* fmt, ...) { (void)fmt; }
static inline void DebugOutTitle(const wchar_t* fmt, ...) { (void)fmt; }
static inline void DebugOutTitle(const char* fmt, ...) { (void)fmt; }
static inline void SetDebugWindow(void*) {}
