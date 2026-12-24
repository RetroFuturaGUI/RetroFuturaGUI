#pragma once
#include "config.hpp"
#if defined(_MSC_VER)
    #pragma warning(push)
    #pragma warning(disable: 4201)
#endif

namespace RetroFuturaGUI
{
    struct Vector4
    {
        union
        {
            struct
            {
                f32 _X;
                f32 _Y;
                f32 _Z;
                f32 _W;
            };

            struct
            {
                f32 _R;
                f32 _G;
                f32 _B;
                f32 _A;
            };

            struct
            {
                f32 _S;
                f32 _T;
                f32 _P;
                f32 _Q;
            };

            f32 _Data[4];
        };

        Vector4() : _X(0.0f), _Y(0.0f), _Z(0.0f), _W(0.0f) {}
        Vector4(f32 x, f32 y, f32 z, f32 w) : _X(x), _Y(y), _Z(z), _W(w) {}
    };
}

#if defined(_MSC_VER)
    #pragma warning(pop)
#endif
