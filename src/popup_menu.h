#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

// Displays a DPI-aware, dark-themed, mouse-wheel-scrollable popup menu
// with full-width top and bottom scroll indicators parsed from a Win32 HMENU.
// Returns the selected command ID, or 0 if cancelled.
int TrackScrollablePopupMenu(HMENU hMenu, POINT screenPt, HWND ownerHwnd);
