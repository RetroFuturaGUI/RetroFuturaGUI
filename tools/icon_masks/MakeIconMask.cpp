/* Turns one of the library's SVG icons into a picture for the GameCube which reads no SVGs. The picture holds only how much
   of each pixel the icon covers, as GX_TF_I4 (4 bits). Its color comes from the widget while the app runs.
   MakeIconMask <icon.svg> <icon.gx> <longest side in pixels>
*/
#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <lunasvg.h>
#include <print>
#include <string_view>
#include <vector>

//Writes a number the way the console reads it (highest byte first)
static void write(std::vector<uint8_t>& file, const uint32_t value, const uint32_t byteCount)
{
    for(uint32_t byte { byteCount }; 0 < byte; --byte)
        file.push_back(static_cast<uint8_t>(value >> 8 * (byte - 1)));
}

int main(int argumentCount, char** arguments)
{
    constexpr int
        largestSide { 1024 }, //GX's limit
        blockSide { 8 }; //GX reads I4 in blocks of 8 by 8 pixels
    constexpr size_t headerSize { 32 };

    if(4 != argumentCount)
    {
        std::println(stderr, "MakeIconMask <icon.svg> <icon.gx> <longest side in pixels>");
        return 1;
    }

    const std::string_view sideText { arguments[3] };
    int side { 0 };
    std::from_chars(sideText.data(), sideText.data() + sideText.size(), side);

    if(0 >= side || largestSide < side)
    {
        std::println(stderr, "The longest side has to be from 1 to {} pixels", largestSide);
        return 1;
    }

    const std::unique_ptr<lunasvg::Document> document { lunasvg::Document::loadFromFile(arguments[1]) };

    if(!document)
    {
        std::println(stderr, "{} can't be read as an SVG", arguments[1]);
        return 1;
    }

    const float scale { static_cast<float>(side) / std::max(document->width(), document->height()) };
    const int
        width { std::max(1, static_cast<int>(std::lround(document->width() * scale))) },
        height { std::max(1, static_cast<int>(std::lround(document->height() * scale))) };
    const lunasvg::Bitmap picture { document->renderToBitmap(width, height) };

    if(picture.isNull())
    {
        std::println(stderr, "{} can't be drawn", arguments[1]);
        return 1;
    }

    //The header of Roux's converted pictures (Roux/packages/core/src/pictures/GxTexture.ts)
    std::vector<uint8_t> file { 'R', 'F', 'G', 'X' };
    write(file, width, 2);
    write(file, height, 2);
    write(file, 0, 4); //GX_TF_I4
    write(file, width, 2);
    write(file, height, 2);
    file.resize(headerSize);

    const auto coverageAt = [&](const int x, const int y) -> uint8_t
    {
        if(width <= x || height <= y)
            return 0;

        const uint8_t alpha { picture.data()[static_cast<size_t>(y) * picture.stride() + static_cast<size_t>(x) * 4 + 3] };
        return static_cast<uint8_t>((alpha * 15 + 127) / 255);
    };

    for(int top { 0 }; height > top; top += blockSide)
    {
        for(int left { 0 }; width > left; left += blockSide)
        {
            for(int y { top }; top + blockSide > y; ++y)
            {
                for(int x { left }; left + blockSide > x; x += 2)
                    file.push_back(static_cast<uint8_t>(coverageAt(x, y) << 4 | coverageAt(x + 1, y)));
            }
        }
    }

    std::ofstream target { arguments[2], std::ios::binary };
    target.write(reinterpret_cast<const char*>(file.data()), static_cast<std::streamsize>(file.size()));

    if(!target)
    {
        std::println(stderr, "{} can't be written", arguments[2]);
        return 1;
    }

    std::println("{}: {} x {} pixels, {} bytes", arguments[2], width, height, file.size());
    return 0;
}