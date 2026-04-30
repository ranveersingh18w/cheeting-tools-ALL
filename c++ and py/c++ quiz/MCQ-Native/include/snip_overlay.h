#pragma once
#ifndef SNIP_OVERLAY_H
#define SNIP_OVERLAY_H

#include <windows.h>

// Show snipping overlay and let user select region
// Returns true if region selected, false if cancelled
bool ShowSnippingOverlay(RECT* outRect);

#endif // SNIP_OVERLAY_H
