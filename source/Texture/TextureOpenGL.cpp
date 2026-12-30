#include "Texture.hpp"
#include "TextureSizes.hpp"
#include <algorithm>
#include <cmath>
#include <lunasvg.h>
#include <memory>

void RetroFuturaGUI::Texture::uploadToGPU()
{
    if (_texture.empty())
        return;

    glGenTextures(1, &_id);
    glBindTexture(GL_TEXTURE_2D, _id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    TextureSizes::Upload(GL_RGBA, _resolution._X, _resolution._Y, GL_RGBA, GL_UNSIGNED_BYTE, _texture.data());
    glGenerateMipmap(GL_TEXTURE_2D);

    // The GPU now owns the pixel data. Drop the CPU-side copy instead of holding both forever
    _texture.clear();
    _texture.shrink_to_fit();
}

std::optional<RetroFuturaGUI::DecodedImage> RetroFuturaGUI::Texture::decodeSvg(std::span<const u8> bytes, const bool flipVertically, const i32 maxSide)
{
    std::unique_ptr<lunasvg::Document> document { lunasvg::Document::loadFromData(reinterpret_cast<const char*>(bytes.data()), bytes.size()) };

    if(!document)
        return std::nullopt;

    //Drawn to fit the side asked for, which keeps it sharp at any size; otherwise at the size the document gives
    const f32
        documentWidth { document->width() },
        documentHeight { document->height() },
        longest { std::max(documentWidth, documentHeight) },
        scale { 0 < maxSide && 0.0f < longest ? static_cast<f32>(maxSide) / longest : 1.0f };
    const f64
        drawnWidth { static_cast<f64>(documentWidth) * scale },
        drawnHeight { static_cast<f64>(documentHeight) * scale };

    //A document can declare any size, so it's checked in floating point before rounding to pixels. NaN fails it too
    if(!(static_cast<f64>(_maxDecodedPixels) >= drawnWidth * drawnHeight))
        return std::nullopt;

    const i64
        renderWidth { std::llround(drawnWidth) },
        renderHeight { std::llround(drawnHeight) };

    if(!isDecodableSize(renderWidth, renderHeight))
        return std::nullopt;

    const lunasvg::Bitmap bitmap { document->renderToBitmap(static_cast<i32>(renderWidth), static_cast<i32>(renderHeight)) };

    if(bitmap.isNull())
        return std::nullopt;

    /* The pixels below are laid out to the bitmap's dimensions, so the resolution has to come from the
       bitmap too. Taking it from the document truncates its float size (a 255.99998 wide document
       reports 255 against a 256 wide bitmap) and the upload then reads every row one pixel short,
       shearing the image diagonally */
    const u32
        width { static_cast<u32>(bitmap.width()) },
        height { static_cast<u32>(bitmap.height()) };
    const uSize
        sourceStride { static_cast<uSize>(bitmap.stride()) },
        rowBytes { static_cast<uSize>(width) * 4 };
    DecodedImage image { ._Pixels = std::vector<u8>(rowBytes * height), ._Resolution = IntVector2(static_cast<i32>(width), static_cast<i32>(height)), ._SourceResolution = IntVector2(static_cast<i32>(std::lround(documentWidth)), static_cast<i32>(std::lround(documentHeight))), ._IsFlipped = false };

    //lunasvg writes premultiplied BGRA. The texture wants straight RGBA
    for(uSize row { 0 }; row < height; ++row)
    {
        const u8* sourceRow { bitmap.data() + row * sourceStride };
        u8* targetRow { image._Pixels.data() + row * rowBytes };

        for(uSize column { 0 }; column < width; ++column)
        {
            const u8* source { sourceRow + column * 4 };
            u8* target { targetRow + column * 4 };
            const u8 alpha { source[3] };

            if(0 == alpha)
            {
                target[0] = target[1] = target[2] = target[3] = 0;
                continue;
            }

            target[0] = static_cast<u8>(std::min(255, source[2] * 255 / alpha));
            target[1] = static_cast<u8>(std::min(255, source[1] * 255 / alpha));
            target[2] = static_cast<u8>(std::min(255, source[0] * 255 / alpha));
            target[3] = alpha;
        }
    }

    if(flipVertically)
        flipRows(image);

    return image;
}