#pragma region Globals
#define internal static
#define local_persist static
#define global_variable static
#pragma endregion

#pragma once

using wchar = short;

using int8 = char;
using uint8 = unsigned char;

using int16 = short;
using uint16 = unsigned short;

using int32 = int;
using uint32 = unsigned int;

using int64 = long long;
using uint64 = unsigned long long;

using real32 = float;
using real64 = double;

using bool8 = int8;
using bool16 = int16;
using bool32 = int32;

constexpr real32 PI32 = 3.14159265358979323846264338327950288419716939937510582097494459230781640628620899f;
constexpr real64 PI64 = 3.14159265358979323846264338327950288419716939937510582097494459230781640628620899;

struct Vec2
{
    real32 Y;
    real32 X;
};

#define  ArrayCount(Array) (sizeof(Array) / sizeof(Array[0]))
