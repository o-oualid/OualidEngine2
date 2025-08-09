#include "Game.h"

#include <cmath>

void RenderWeirdGradient(const RenderBuffer* RenderBuffer, int32 XOffset, int32 YOffset)
{
    int32 Pitch = RenderBuffer->Width * 4;
    uint8* Row = (uint8*)RenderBuffer->Memory;
    for (int32 y = 0; y < RenderBuffer->Height; y++)
    {
        uint32* Pixel = (uint32*)Row;
        for (int32 x = 0; x < RenderBuffer->Width; x++)
        {
            // BB GG RR xx
            //0x xxBBGGRR
            uint8 R = 0;
            uint8 G = (uint8)(y + YOffset);
            uint8 B = (uint8)(x + XOffset);
            uint8 P = 255;

            *Pixel++ = P << 24 | R << 16 | G << 8 | B;
        }
        Row += Pitch;
    }
}


void OutputSound(SoundBuffer* SoundBuffer, int32 ToneHz)
{
    local_persist real32 tSine = 0;
    real32 Volume = 3000;
    real32 WavePeriod = (real32)SoundBuffer->SamplesPerSecond / (real32)ToneHz;

    int16* SampleOut = SoundBuffer->Samples;
    for (int32 SampleIndex = 0; SampleIndex < SoundBuffer->SampleCount; SampleIndex++)
    {
        real32 SineValue = sinf(tSine);
        int16 SampleValue = (int16)(SineValue * Volume);
        *SampleOut++ = SampleValue;
        *SampleOut++ = SampleValue;
        tSine += 2.0f * PI32 / WavePeriod;
    }
}

void GameUpdateAndRender(GameInput* Input, SoundBuffer* SoundBuffer, RenderBuffer* RenderBuffer)
{
    local_persist int32 XOffset = 0;
    local_persist int32 YOffset = 0;
    local_persist int32 ToneHz = 256;

    GameControllerInput* Input0 = &Input->Controllers[0];
    if (Input0->IsAnalog)
    {
        ToneHz = 265 + (int32)(128.0f * Input0->RightStick.End.Y);
        XOffset -= (int32)4.0f * Input0->LeftStick.End.X;
        YOffset += (int32)4.0f * Input0->LeftStick.End.Y;
    }

    if (Input0->Down.WasPressed)
    {
        XOffset += 1;
    }


    //allow sample offsets for more robust platform option
    OutputSound(SoundBuffer, ToneHz);
    RenderWeirdGradient(RenderBuffer, XOffset, YOffset);
}
