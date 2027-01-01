#pragma once
#include "IncludeHelper.hpp"
#include <cstdlib>
#include <malloc.h>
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

    /// @brief Returns memory on a multiple of 32. Its size rounded up to one, so nothing else shares its last cache line. Empty when there is none left
    inline AlignedMemory AllocateAligned(const uSize byteCount)
    {
        return AlignedMemory { static_cast<u8*>(memalign(32, (byteCount + 31) & ~static_cast<uSize>(31))) };
    }
}