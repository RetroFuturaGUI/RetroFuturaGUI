#pragma once
#include "IncludeHelper.hpp"
#include <cstdlib>
#include <memory>

namespace RetroFuturaGUI
{
    /// @brief Frees what memalign gave
    struct AlignedMemoryDeleter
    {
        void operator()(u8* memory) const
        {
            free(memory);
        }
    };

    /// @brief Memory from memalign, for what GX reads itself. Textures and display lists lie on multiples of 32 bytes
    using AlignedMemory = std::unique_ptr<u8, AlignedMemoryDeleter>;
}