#pragma once

global_variable bool32 Running = true;
global_variable LPDIRECTSOUNDBUFFER Win32SoundBuffer;
#include "IntegerTypes.h"

struct SoundOutput
{
    int32 SamplesPerSecond;
    int32 RunningSampleIndex;
    int32 BytesPerSample;
    int32 BufferSize;
    int32 LatencySampleCount;
    bool32 Playing;
};

struct win32_OffscreenBuffer
{
    BITMAPINFO Info;
    int32 Width;
    int32 Height;
    void* Memory;
};
