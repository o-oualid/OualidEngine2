#pragma once
#include "IntegerTypes.h"

struct RenderBuffer
{
    // Pixels are always 32 bit wide
    void* Memory;
    int32 Width;
    int32 Height;
};

struct SoundBuffer
{
    int32 SamplesPerSecond;
    int32 SampleCount;
    int16* Samples;
};

struct GameButtonState
{
    int32 HalfTransitionsCount;
    int32 WasPressed;
};

struct GameStickState
{
    Vec2 Start;
    Vec2 Min;
    Vec2 Max;
    Vec2 End;
};

struct TriggrtButtonState
{
    real32 Start;
    real32 Min;
    real32 Max;
    real32 End;
};


struct GameControllerInput
{
    bool32 IsAnalog;

    GameStickState LeftStick;
    GameStickState RightStick;

    TriggrtButtonState LeftTrigger;
    TriggrtButtonState RightTrigger;

    union
    {
        GameButtonState Buttons[14];
        struct
        {
            GameButtonState DpadUp;
            GameButtonState DpadLeft;
            GameButtonState DpadDown;
            GameButtonState DpadRight;

            GameButtonState Up;
            GameButtonState Right;
            GameButtonState Down;
            GameButtonState Left;

            GameButtonState LeftShoulder;
            GameButtonState RightShoulder;

            GameButtonState LeftThumb;
            GameButtonState RightThumb;

            GameButtonState Start;
            GameButtonState Back;
        };
    };
};

struct GameInput
{
    GameControllerInput Controllers[4];
};

void RenderWeirdGradient(const RenderBuffer* RenderBuffer, int32 XOffset, int32 YOffset);

//input bitmap and sound and timing
void GameUpdateAndRender(GameInput* Input, SoundBuffer* SoundBuffer, RenderBuffer* RenderBuffer);
