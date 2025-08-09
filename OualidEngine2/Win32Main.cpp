// ReSharper disable CppCStyleCast
#include "IntegerTypes.h"
#include "Game.h"

#include <array>
#include <cstdio>
#include <windows.h>
#include <dwmapi.h>
#include <xinput.h>
#include <dsound.h>

#include "Win32Main.h"

#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif


#define DIRECT_SOUND_CREATE(name) HRESULT WINAPI name(LPCGUID pcGuidDevice,LPDIRECTSOUND *ppDS,LPUNKNOWN pUnkOuter);
typedef DIRECT_SOUND_CREATE(direct_sound_create);


global_variable win32_OffscreenBuffer Win32RenderBuffer;

struct win32_WindowDimension
{
    int32 Width;
    int32 Height;
};

internal win32_WindowDimension Win32GetWindowDimension(HWND WindowHandle)
{
    win32_WindowDimension Result;
    RECT ClientRect;
    GetClientRect(WindowHandle, &ClientRect);
    Result.Width = ClientRect.right - ClientRect.left;
    Result.Height = ClientRect.bottom - ClientRect.top;
    return Result;
}


internal void Win32ResizeDIBSection(win32_OffscreenBuffer* Buffer, win32_WindowDimension WindowDimension)
{
    if (Buffer->Memory)
    {
        VirtualFree(Buffer->Memory, 0,MEM_RELEASE);
    }
    Buffer->Width = WindowDimension.Width;
    Buffer->Height = WindowDimension.Height;

    Buffer->Info.bmiHeader.biSize = sizeof(Buffer->Info.bmiHeader);
    Buffer->Info.bmiHeader.biWidth = WindowDimension.Width;
    Buffer->Info.bmiHeader.biHeight = -WindowDimension.Height;
    Buffer->Info.bmiHeader.biPlanes = 1;
    Buffer->Info.bmiHeader.biBitCount = 32;
    Buffer->Info.bmiHeader.biCompression = BI_RGB;

    int32 BitmapMemorySize = 4 * WindowDimension.Width * WindowDimension.Height;
    Buffer->Memory = VirtualAlloc(0, BitmapMemorySize,MEM_COMMIT,PAGE_READWRITE);
}


internal void Win32CopyBufferToWindow(HDC DeviceContext, const win32_OffscreenBuffer* Buffer,
                                      win32_WindowDimension WindowDimension)
{
    StretchDIBits(DeviceContext,
                  /*X, Y, Width, Height,
                  X, Y, Width, Height,*/
                  0, 0, WindowDimension.Width, WindowDimension.Height,
                  0, 0, Buffer->Width, Buffer->Height,
                  Buffer->Memory, &Buffer->Info,
                  DIB_RGB_COLORS, SRCCOPY);
}


LRESULT Win32MainWindowCallback(HWND WindowHandle, UINT Message, WPARAM WParam, LPARAM LParam)
{
    LRESULT Result = 0;
    switch (Message)
    {
    case WM_CLOSE:
        {
            Running = false;
            //TODO: handle this with a message to the user
        }
        break;
    case WM_DESTROY:
        {
            //TODO: handle this as an error, reconstruct window?
            Running = false;
            OutputDebugStringA("WM_DESTROY\n");
        }
        break;
    case WM_ACTIVATEAPP:
        {
            OutputDebugStringA("WM_ACTIVATEAPP\n");
        }
        break;

    case WM_SYSKEYUP:
    case WM_SYSKEYDOWN:
    case WM_KEYUP:
    case WM_KEYDOWN:
        {
            uint32 VCode = (uint32)WParam;
            bool32 WasDown = (LParam & 1 << 30) != 0;
            bool32 IsDown = (WParam & 1 << 31) == 0;
            if (WasDown == IsDown) { break; }
            switch (VCode)
            {
            case 'W': OutputDebugStringA("W\n");
                break;
            case 'A': OutputDebugStringA("A\n");
                break;
            case 'S': OutputDebugStringA("S\n");
                break;
            case 'D': OutputDebugStringA("D\n");
                break;
            case 'Q': OutputDebugStringA("Q\n");
                break;
            case 'E': OutputDebugStringA("E\n");
                break;
            case VK_LEFT: OutputDebugStringA("Left\n");
                break;
            case VK_RIGHT: OutputDebugStringA("Right\n");
                break;
            case VK_UP: OutputDebugStringA("Up\n");
                break;
            case VK_DOWN: OutputDebugStringA("Down\n");
                break;
            case VK_SPACE: OutputDebugStringA("Space\n");
                break;
            case VK_ESCAPE:
                {
                    OutputDebugStringA("Escape");
                    if (IsDown)
                    {
                        OutputDebugStringA(" Down");
                    }
                    if (WasDown)
                    {
                        OutputDebugStringA(" Was Down");
                    }
                    OutputDebugStringA("\n");
                }
                break;
            case VK_F4:
                {
                    const bool32 IsAltKeyDown = (LParam & 1 << 29);
                    if (IsAltKeyDown)
                    {
                        Running = false;
                    }
                }
            }
        }
        break;
    case WM_PAINT:
        {
            PAINTSTRUCT Paint;
            HDC DeviceContext = BeginPaint(WindowHandle, &Paint);
            Win32CopyBufferToWindow(DeviceContext, &Win32RenderBuffer, Win32GetWindowDimension(WindowHandle));
            EndPaint(WindowHandle, &Paint);
        }
        break;
    default:
        {
            Result = DefWindowProc(WindowHandle, Message, WParam, LParam);
        }
    }

    return Result;
}


internal void Win32InnitDSound(HWND Window, int32 SamplesPerSecond, int32 BufferSize)
{
    HMODULE DSoundLibrary = LoadLibraryA("dsound.dll");
    if (!DSoundLibrary) { return; }
    direct_sound_create* DirectSoundCreate = (direct_sound_create*)GetProcAddress(DSoundLibrary, "DirectSoundCreate");
    LPDIRECTSOUND DirectSound;
    if (!DirectSoundCreate || !(SUCCEEDED(DirectSoundCreate(0, &DirectSound, 0)))) { return; }
    if (!(SUCCEEDED(DirectSound->SetCooperativeLevel(Window,DSSCL_PRIORITY)))) { return; }

    DSBUFFERDESC PrimaryBufferDescription{};
    PrimaryBufferDescription.dwSize = sizeof(PrimaryBufferDescription);
    PrimaryBufferDescription.dwFlags = DSBCAPS_PRIMARYBUFFER;

    LPDIRECTSOUNDBUFFER PrimarySoundBuffer;
    if (!(SUCCEEDED(DirectSound->CreateSoundBuffer(&PrimaryBufferDescription, &PrimarySoundBuffer, 0)))) { return; }

    WAVEFORMATEX WaveFormat{};
    WaveFormat.wFormatTag = WAVE_FORMAT_PCM;
    WaveFormat.nChannels = 2;
    WaveFormat.nSamplesPerSec = SamplesPerSecond;
    WaveFormat.wBitsPerSample = 16;
    WaveFormat.nBlockAlign = WaveFormat.nChannels * WaveFormat.wBitsPerSample / 8;
    WaveFormat.nAvgBytesPerSec = WaveFormat.nSamplesPerSec * WaveFormat.nBlockAlign;
    WaveFormat.cbSize = 0;
    if (!SUCCEEDED(PrimarySoundBuffer->SetFormat(&WaveFormat))) { return; }

    DSBUFFERDESC SecondaryBufferDescription{};
    SecondaryBufferDescription.dwSize = sizeof(SecondaryBufferDescription);
    SecondaryBufferDescription.dwFlags = 0;
    SecondaryBufferDescription.dwBufferBytes = BufferSize;
    SecondaryBufferDescription.lpwfxFormat = &WaveFormat;

    if (!(SUCCEEDED(DirectSound->CreateSoundBuffer(&SecondaryBufferDescription, &Win32SoundBuffer, 0)))) { return; }
}


void Win32FillSoundBuffer(SoundOutput& SoundOutput, DWORD ByteToLock, DWORD BytesToWrite, SoundBuffer* SoundBuffer)
{
    VOID* Region1;
    DWORD Region1Size;
    VOID* Region2;
    DWORD Region2Size;


    if (!SUCCEEDED(Win32SoundBuffer->Lock(ByteToLock,BytesToWrite,
        &Region1, &Region1Size,
        &Region2, &Region2Size,0))) { return; }

    //Assert that region1/2 sizes are valid

    DWORD Region1SampleCount = Region1Size / SoundOutput.BytesPerSample;
    DWORD Region2SampleCount = Region2Size / SoundOutput.BytesPerSample;

    int16* SourceSample = SoundBuffer->Samples;

    int16* SampleOut = (int16*)Region1;
    for (DWORD SampleIndex = 0; SampleIndex < Region1SampleCount; SampleIndex++)
    {
        *SampleOut++ = *SourceSample++;
        *SampleOut++ = *SourceSample++;
        SoundOutput.RunningSampleIndex++;
    }

    SampleOut = (int16*)Region2;
    for (DWORD SampleIndex = 0; SampleIndex < Region2SampleCount; SampleIndex++)
    {
        *SampleOut++ = *SourceSample++;
        *SampleOut++ = *SourceSample++;
        SoundOutput.RunningSampleIndex++;
    }
    Win32SoundBuffer->Unlock(Region1, Region1Size, Region2, Region2Size);
}

void Win32ClearBuffer(SoundOutput& SoundOutput)
{
    VOID* Region1;
    DWORD Region1Size;
    VOID* Region2;
    DWORD Region2Size;


    if (!SUCCEEDED(Win32SoundBuffer->Lock(0,SoundOutput.BufferSize,
        &Region1, &Region1Size,
        &Region2, &Region2Size,0))) { return; }

    //Assert that region1/2 sizes are valid


    int16* SampleOut = (int16*)Region1;
    for (DWORD ByteIndex = 0; ByteIndex < Region1Size; --ByteIndex)
    {
        *SampleOut++ = 0;
    }

    SampleOut = (int16*)Region2;
    for (DWORD ByteIndex = 0; ByteIndex < Region2Size; --ByteIndex)
    {
        *SampleOut++ = 0;
    }
    Win32SoundBuffer->Unlock(Region1, Region1Size, Region2, Region2Size);
};


void Win32ProccessxInputDigialButton(GameButtonState& ButtonState, const GameButtonState OldState, WORD XInputButtonsState, DWORD ButtonBit)
{
    ButtonState.WasPressed = XInputButtonsState & ButtonBit;
    ButtonState.HalfTransitionsCount = (OldState.WasPressed && !ButtonState.WasPressed) ? 1 : 0;
}

int WinMain(HINSTANCE Instance, HINSTANCE PrevInstance, LPSTR CmdLine, int ShowCmd)
{
    WNDCLASS WindowClass{};
    WindowClass.style = CS_OWNDC | CS_HREDRAW | CS_VREDRAW;
    WindowClass.lpfnWndProc = &Win32MainWindowCallback;
    WindowClass.hInstance = Instance;
    //WindowClass.hIcon=;
    WindowClass.lpszClassName = L"Oualid Engine Window";

    if (!RegisterClass(&WindowClass))
    {
        return 1;
    }
    HWND WindowHandle = CreateWindowEx(
        0, WindowClass.lpszClassName,
        L"Oualid Engine",
        WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        CW_USEDEFAULT,CW_USEDEFAULT,
        CW_USEDEFAULT,CW_USEDEFAULT,
        0, 0, Instance, 0);

    BOOL value = TRUE;
    DwmSetWindowAttribute(WindowHandle, DWMWA_USE_IMMERSIVE_DARK_MODE, &value, sizeof(value));
    Win32ResizeDIBSection(&Win32RenderBuffer, Win32GetWindowDimension(WindowHandle));
    if (!WindowHandle) { return 1; }
    Running = true;
    uint64 LastCycleCount = __rdtsc();
    LARGE_INTEGER PerformanceCounterFrequency{};
    QueryPerformanceFrequency(&PerformanceCounterFrequency);
    LARGE_INTEGER LastCounter;
    QueryPerformanceCounter(&LastCounter);


    SoundOutput Win32Sound{};
    Win32Sound.SamplesPerSecond = 48000;
    Win32Sound.BytesPerSample = sizeof(int16) * 2;
    Win32Sound.BufferSize = Win32Sound.SamplesPerSecond * Win32Sound.BytesPerSample;
    Win32Sound.RunningSampleIndex = 0;
    Win32Sound.LatencySampleCount = Win32Sound.SamplesPerSecond / 15;
    Win32Sound.Playing = false;
    int16* SoundMemory = (int16*)VirtualAlloc(0, Win32Sound.BufferSize, MEM_COMMIT,PAGE_READWRITE);

    Win32InnitDSound(WindowHandle, Win32Sound.SamplesPerSecond, Win32Sound.SamplesPerSecond * Win32Sound.BytesPerSample);
    Win32ClearBuffer(Win32Sound);

    Win32Sound.Playing = true;
    Win32SoundBuffer->Play(0, 0, DSBPLAY_LOOPING);
    GameInput Input[2]{};
    GameInput* NewInput = &Input[0];
    GameInput* OldInput = &Input[1];
    while (Running)
    {
        MSG Message;

        while (PeekMessage(&Message, WindowHandle, 0, 0,PM_REMOVE))
        {
            if (Message.message == WM_QUIT) { Running = false; }
            TranslateMessage(&Message);
            DispatchMessage(&Message);
        }

#pragma region Input
        //TODO: should we pull this more frequently


        int32 NumberOfControllers = XUSER_MAX_COUNT;
        if (XUSER_MAX_COUNT > ArrayCount(NewInput->Controllers))
        {
            NumberOfControllers = ArrayCount(NewInput->Controllers);
        }
        for (DWORD ControllerIndex = 0; ControllerIndex < NumberOfControllers; ++ControllerIndex)
        {
            XINPUT_STATE State;
            GameControllerInput& Controller = NewInput->Controllers[ControllerIndex];
            GameControllerInput& OldController = OldInput->Controllers[ControllerIndex];
            if (XInputGetState(ControllerIndex, &State) != ERROR_SUCCESS)
            {
                //TODO: handle the controller not being available
                continue;
            }
            Controller.IsAnalog = true;
            //TODO: see if State.dwPacketNumber increments too rapidly 
            XINPUT_GAMEPAD Gamepad = State.Gamepad;
            WORD ButtonsState = Gamepad.wButtons;

            Win32ProccessxInputDigialButton(Controller.DpadUp, OldController.DpadUp, ButtonsState,XINPUT_GAMEPAD_DPAD_UP);
            Win32ProccessxInputDigialButton(Controller.DpadDown, OldController.DpadDown, ButtonsState,XINPUT_GAMEPAD_DPAD_DOWN);
            Win32ProccessxInputDigialButton(Controller.DpadLeft, OldController.DpadLeft, ButtonsState,XINPUT_GAMEPAD_DPAD_LEFT);
            Win32ProccessxInputDigialButton(Controller.DpadRight, OldController.DpadRight, ButtonsState,XINPUT_GAMEPAD_DPAD_RIGHT);


            Win32ProccessxInputDigialButton(Controller.Down, OldController.Down, ButtonsState,XINPUT_GAMEPAD_A);
            Win32ProccessxInputDigialButton(Controller.Right, OldController.Right, ButtonsState,XINPUT_GAMEPAD_B);
            Win32ProccessxInputDigialButton(Controller.Left, OldController.Left, ButtonsState,XINPUT_GAMEPAD_X);
            Win32ProccessxInputDigialButton(Controller.Up, OldController.Up, ButtonsState,XINPUT_GAMEPAD_Y);

            Win32ProccessxInputDigialButton(Controller.LeftThumb, OldController.LeftThumb, ButtonsState,XINPUT_GAMEPAD_LEFT_THUMB);
            Win32ProccessxInputDigialButton(Controller.RightThumb, OldController.RightThumb, ButtonsState,XINPUT_GAMEPAD_RIGHT_THUMB);

            Win32ProccessxInputDigialButton(Controller.LeftShoulder, OldController.LeftShoulder, ButtonsState,XINPUT_GAMEPAD_LEFT_SHOULDER);
            Win32ProccessxInputDigialButton(Controller.RightShoulder, OldController.RightShoulder, ButtonsState,XINPUT_GAMEPAD_RIGHT_SHOULDER);

            Win32ProccessxInputDigialButton(Controller.Start, OldController.Start, ButtonsState,XINPUT_GAMEPAD_START);
            Win32ProccessxInputDigialButton(Controller.Back, OldController.Back, ButtonsState,XINPUT_GAMEPAD_BACK);


            Controller.LeftStick.Start.X = OldController.LeftStick.End.X;
            Controller.LeftStick.Start.Y = OldController.LeftStick.End.Y;

            real32 LeftStickX = Gamepad.sThumbLX / (32767.0f - XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE);
            real32 LeftStickY = Gamepad.sThumbLY / (32767.0f - XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE);

            Controller.LeftStick.Min.X = LeftStickX;
            Controller.LeftStick.Max.X = LeftStickX;
            Controller.LeftStick.End.X = LeftStickX;

            Controller.LeftStick.Min.Y = LeftStickY;
            Controller.LeftStick.Max.Y = LeftStickY;
            Controller.LeftStick.End.Y = LeftStickY;


            Controller.RightStick.Start.X = OldController.RightStick.End.X;
            Controller.RightStick.Start.Y = OldController.RightStick.End.Y;

            real32 RightStickX = (real32)Gamepad.sThumbRX / (32767.0f - XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE);
            real32 RightStickY = (real32)Gamepad.sThumbRY / (32767.0f - XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE);

            Controller.RightStick.Min.X = RightStickX;
            Controller.RightStick.Max.X = RightStickX;
            Controller.RightStick.End.X = RightStickX;

            Controller.RightStick.Min.Y = RightStickY;
            Controller.RightStick.Max.Y = RightStickY;
            Controller.RightStick.End.Y = RightStickY;


            Controller.RightTrigger.Start = OldController.RightTrigger.End;
            real32 RightTriggerX = (real32)Gamepad.bRightTrigger / 255.0f;
            Controller.RightTrigger.Min = RightTriggerX;
            Controller.RightTrigger.Max = RightTriggerX;
            Controller.RightTrigger.End = RightTriggerX;

            Controller.LeftTrigger.Start = OldController.LeftTrigger.End;
            real32 LeftTriggerX = (real32)Gamepad.bLeftTrigger / 255.0f;
            Controller.LeftTrigger.Min = LeftTriggerX;
            Controller.LeftTrigger.Max = LeftTriggerX;
            Controller.LeftTrigger.End = LeftTriggerX;


            /*if (AButton)
                        {
                            XINPUT_VIBRATION vibration;
                            vibration.wRightMotorSpeed = 255;
                            XInputSetState(ControllerIndex, &vibration);
                        }
                        else
                        {
                            XINPUT_VIBRATION vibration;
                            vibration.wRightMotorSpeed = 0;
                            vibration.wLeftMotorSpeed = 0;
                            XInputSetState(ControllerIndex, &vibration);
                        }*/
        }
        GameInput* TempInput = NewInput;
        NewInput = OldInput;
        OldInput = TempInput;
#pragma endregion

        RenderBuffer RenderBuffer{};
        RenderBuffer.Memory = Win32RenderBuffer.Memory;
        RenderBuffer.Width = Win32RenderBuffer.Width;
        RenderBuffer.Height = Win32RenderBuffer.Height;

        DWORD PlayCursor;
        DWORD WriteCursor;
        DWORD BytesToWrite;
        DWORD ByteToLock;
        bool32 SoundValid = false;
        if (SUCCEEDED(Win32SoundBuffer->GetCurrentPosition(&PlayCursor,&WriteCursor)))
        {
            DWORD TargetCursor = (PlayCursor + Win32Sound.LatencySampleCount * Win32Sound.BytesPerSample) % Win32Sound.BufferSize;
            ByteToLock = (Win32Sound.RunningSampleIndex * Win32Sound.BytesPerSample) % Win32Sound.BufferSize;

            //TODO: more accurate check than ByteToLock == TargetCursor 
            if (ByteToLock == TargetCursor)
            {
                BytesToWrite = Win32Sound.Playing ? 0 : Win32Sound.BufferSize;
            }
            else if (ByteToLock > TargetCursor)
            {
                BytesToWrite = Win32Sound.BufferSize - ByteToLock;
                BytesToWrite += TargetCursor;
            }
            else
            {
                BytesToWrite = TargetCursor - ByteToLock;
            }
            SoundValid = true;
        }
        int16* Samples = SoundMemory;
        SoundBuffer SoundBuffer{};
        SoundBuffer.SamplesPerSecond = Win32Sound.SamplesPerSecond;
        SoundBuffer.Samples = Samples;
        SoundBuffer.SampleCount = SoundValid ? (BytesToWrite / Win32Sound.BytesPerSample) : 0;

        GameUpdateAndRender(NewInput, &SoundBuffer, &RenderBuffer);
        if (SoundValid)
        {
            Win32FillSoundBuffer(Win32Sound, ByteToLock, BytesToWrite, &SoundBuffer);
        }


        HDC DeviceContext = GetDC(WindowHandle);
        Win32CopyBufferToWindow(DeviceContext, &Win32RenderBuffer, Win32GetWindowDimension(WindowHandle));
        ReleaseDC(WindowHandle, DeviceContext);

        uint64 CurrentCycleCount = __rdtsc();
        uint64 CyclesCount = CurrentCycleCount - LastCycleCount;
        LastCycleCount = CurrentCycleCount;

        LARGE_INTEGER EndCounter;
        QueryPerformanceCounter(&EndCounter);
        int64 CounterElapsed = EndCounter.QuadPart - LastCounter.QuadPart;
        real32 Seconds = CounterElapsed * 1000.0f / PerformanceCounterFrequency.QuadPart;
        char Buffer[265];
        sprintf_s(Buffer, "%fms, %ffps, %fmcpf\n", Seconds, 1000 / Seconds,
                  (real32)CyclesCount / (1000.f * 1000.f));
        OutputDebugStringA(Buffer);
        LastCounter = EndCounter;
    }
    Win32SoundBuffer->Stop();
    return 0;
}
