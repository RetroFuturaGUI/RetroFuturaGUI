/* Where a decoder gets a file's bytes from, such as a file on a disc that is read in parts
*/
#pragma once
#include "config.hpp"
#include <span>

namespace RetroFuturaGUI
{
    class IByteSource
    {
    public:
        virtual ~IByteSource() = default;

        /// @brief Reads the next bytes
        /// @return How many it read. Fewer than asked for at the file's end, or while the rest hasn't arrived yet
        virtual uSize Read(std::span<u8> bytes) = 0;

        /// @brief Goes on reading from another place
        /// @param position In bytes from the file's start, at most its size
        virtual bool Seek(const uSize position) = 0;

        /// @brief The whole file's size in bytes
        virtual uSize GetSize() const = 0;
    };
}