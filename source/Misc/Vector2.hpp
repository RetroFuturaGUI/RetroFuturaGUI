#pragma once
#include "config.hpp"
#if defined(_MSC_VER)
    #pragma warning(push)
    #pragma warning(disable: 4201)
#endif

namespace RetroFuturaGUI
{
    struct Vector2
    {
        union
        {
            struct
            {
                f32 _X;
                f32 _Y;
            };

            struct
            {
                f32 _S;
                f32 _T;
            };

            f32 _Data[2];
        };

        Vector2() : _X(0.0f), _Y(0.0f) {}
        Vector2(f32 x, f32 y) : _X(x), _Y(y) {}
    };
}

#if defined(_MSC_VER)
    #pragma warning(pop)
#endif
