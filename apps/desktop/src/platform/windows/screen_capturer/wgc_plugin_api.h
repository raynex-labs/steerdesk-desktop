/*
 * @Author: DI JUNKUN
 * @Date: 2026-03-20
 * Copyright (c) 2026 by DI JUNKUN, All Rights Reserved.
 */

#ifndef _WGC_PLUGIN_API_H_
#define _WGC_PLUGIN_API_H_

#include "screen_capturer.h"

namespace steerdesk {
class ScreenCapturer;
}

#if defined(_WIN32) && defined(STEERDESK_WGC_PLUGIN_BUILD)
#define STEERDESK_WGC_PLUGIN_API __declspec(dllexport)
#else
#define STEERDESK_WGC_PLUGIN_API
#endif

extern "C" {
using SteerDeskWgcReadFrameRate = int (*)(const void* context);
STEERDESK_WGC_PLUGIN_API steerdesk::ScreenCapturer*
SteerDeskCreateWgcCapturer();
STEERDESK_WGC_PLUGIN_API void SteerDeskDestroyWgcCapturer(
    steerdesk::ScreenCapturer* capturer);
// Optional extensions; they do not change ScreenCapturer's virtual ABI.
STEERDESK_WGC_PLUGIN_API steerdesk::ScreenCapturer*
SteerDeskCreateWgcCapturerWithFrameRate(SteerDeskWgcReadFrameRate read_rate,
                                        const void* context);
STEERDESK_WGC_PLUGIN_API int SteerDeskSetWgcCursorCapture(
    steerdesk::ScreenCapturer* capturer, bool enabled);
STEERDESK_WGC_PLUGIN_API bool SteerDeskWgcFrameCapturesCursor();
STEERDESK_WGC_PLUGIN_API bool SteerDeskWgcFrameIsRepeat();
STEERDESK_WGC_PLUGIN_API void SteerDeskSetWgcPointerRefresh(
    steerdesk::ScreenCapturer* capturer, bool enabled);
}

#endif
