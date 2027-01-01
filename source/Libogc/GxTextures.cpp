#include "GxTextures.hpp"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <print>

u32 RetroFuturaGUI::GxTextures::CreateCoverage(const u32 width, const u32 height, const bool isSmoothed)
{
    if(0 == width || 0 == height || _MaxSide < width || _MaxSide < height)
        return 0;

    if(0 != width % _pageBlockWidth || 0 != height % _pageBlockHeight)
        return 0;

    const uSize size { getByteCount(GX_TF_I8, width, height) };
    Texture texture { ._Texels = allocate(size), ._Format = GX_TF_I8, ._Width = width, ._Height = height, ._IsPage = true, ._IsSmoothed = isSmoothed };

    if(!texture._Texels)
        return 0;

    const u8* texels { texture._Texels.get() };
    std::memset(texture._Texels.get(), 0, size);
    DCFlushRange(texture._Texels.get(), size);
    return add(std::move(texture), texels);
}

void RetroFuturaGUI::GxTextures::WriteCoverage(const u32 texture, const u32 x, const u32 y, const u32 width, const u32 height, std::span<const u8> pixels)
{
    Texture* target { find(texture) };

    if(!target)
        return;

    if(!target->_Texels)
        return;

    if(0 == width || 0 == height || !target->_IsPage)
        return;

    if(target->_Width < x + width || target->_Height < y + height || pixels.size() < static_cast<uSize>(width) * height)
        return;

    u8* texels { target->_Texels.get() };
    const u32 blockRowSize { target->_Width * _pageBlockHeight };

    for(uSize row { 0 }; row < height; ++row)
    {
        const u32 targetY { y + row };
        u8* blockRow { texels + targetY / _pageBlockHeight * blockRowSize + targetY % _pageBlockHeight * _pageBlockWidth };

        for(uSize column { 0 }; column < width; ++column)
        {
            const u32 targetX { x + column };
            blockRow[targetX / _pageBlockWidth * _blockSize + targetX % _pageBlockWidth] = pixels[row * width + column];
        }
    }

    //GX reads the memory itself past the processor's cache
    const u32
        firstBlockRow { y / _pageBlockHeight },
        lastBlockRow { (y + height - 1) / _pageBlockHeight };
    DCFlushRange(texels + firstBlockRow * blockRowSize, (lastBlockRow - firstBlockRow + 1) * blockRowSize);
    markChanged(*target);
    _areTexturesChanged = true;
}

void RetroFuturaGUI::GxTextures::SetPictureSqueezed(const bool isSqueezed)
{
    _isPictureSqueezed = isSqueezed;
}

u32 RetroFuturaGUI::GxTextures::CreateConverted(std::span<const u8> file)
{
    if(!IsConverted(file))
        return 0;

    const u32
        copyCount { file[_copyCountOffset] },
        format { static_cast<u32>(file[_formatOffset]) << 16 | readU16(file, _formatOffset + 1) },
        width { readU16(file, _widthOffset) },
        height { readU16(file, _heightOffset) };

    if(0 == width || 0 == height || _MaxSide < width || _MaxSide < height)
        return 0;

    //GX halves the sides itself to find the copies, down to a single pixel
    if(0 < copyCount && (!std::has_single_bit(width) || !std::has_single_bit(height) || std::bit_width(std::max(width, height)) <= copyCount))
        return 0;

    uSize size { getByteCount(format, width, height) };

    if(0 == size)
        return 0;

    for(u32 copy { 1 }; copy <= copyCount; ++copy)
        size += getByteCount(format, std::max(width >> copy, 1u), std::max(height >> copy, 1u));

    if(file.size() < _headerSize + size)
        return 0;

    return add(Texture { ._Format = format, ._Width = width, ._Height = height, ._CopyCount = copyCount, ._ShownSize = GetConvertedSize(file) }, file.data() + _headerSize);
}

u32 RetroFuturaGUI::GxTextures::CreateConverted(LoadedFile&& file)
{
    const u32 texture { CreateConverted(file._Bytes) };
    Texture* created { find(texture) };

    if(!created)
        return 0;

    created->_Texels = std::move(file._Memory);
    return texture;
}

bool RetroFuturaGUI::GxTextures::IsConverted(std::span<const u8> file)
{
    return _headerSize <= file.size() && 0 == std::memcmp(file.data(), "RFGX", 4);
}

RetroFuturaGUI::IntVector2 RetroFuturaGUI::GxTextures::GetConvertedSize(std::span<const u8> file)
{
    if(!IsConverted(file))
        return IntVector2(0);

    return IntVector2(readU16(file, _shownWidthOffset), readU16(file, _shownHeightOffset));
}

u32 RetroFuturaGUI::GxTextures::CreatePicture(std::span<const u8> pixels, const IntVector2& size, const IntVector2& shownSize)
{
    if(0 >= size._X || 0 >= size._Y || static_cast<i32>(_MaxSide) < size._X || static_cast<i32>(_MaxSide) < size._Y)
        return 0;

    const u32
        width { static_cast<u32>(size._X) },
        height { static_cast<u32>(size._Y) };
    const uSize pixelCount { static_cast<uSize>(width) * height };

    if(pixels.size() < pixelCount * 4)
        return 0;

    //As Roux picks them, but for the compressed one, which takes too long here
    bool
        isOpaque { true },
        isGray { true };

    for(uSize at { 0 }; at < pixelCount * 4; at += 4)
    {
        isOpaque = isOpaque && 255 == pixels[at + 3];
        isGray = isGray && pixels[at] == pixels[at + 1] && pixels[at] == pixels[at + 2];
    }

    const u32
        format { static_cast<u32>(!isOpaque ? GX_TF_RGB5A3 : isGray ? GX_TF_I8 : GX_TF_RGB565) },
        blockWidth { GX_TF_I8 == format ? 8u : 4u },
        blockHeight { 4 };
    const uSize byteCount { getByteCount(format, width, height) };
    Texture texture { ._Texels = allocate(byteCount), ._Format = format, ._Width = width, ._Height = height, ._ShownSize = shownSize };

    if(!texture._Texels)
        return 0;

    u8* target { texture._Texels.get() };

    for(uSize top { 0 }; top < height; top += blockHeight)
    {
        for(uSize left { 0 }; left < width; left += blockWidth)
        {
            for(uSize texel { 0 }; texel < blockWidth * blockHeight; ++texel)
            {
                //Past the edges the last pixels go on, so nothing foreign is blended in there
                const uSize
                    x { std::min<uSize>(left + texel % blockWidth, width - 1) },
                    y { std::min<uSize>(top + texel / blockWidth, height - 1) };
                const u8* pixel { pixels.data() + ((height - 1 - y) * width + x) * 4 };

                if(GX_TF_I8 == format)
                {
                    *target++ = pixel[0];
                    continue;
                }

                const u16 color { GX_TF_RGB565 == format ? toRgb565(pixel) : toRgb5a3(pixel) };
                *target++ = static_cast<u8>(color >> 8);
                *target++ = static_cast<u8>(color);
            }
        }
    }

    const u8* texels { texture._Texels.get() };
    DCFlushRange(texture._Texels.get(), byteCount);
    return add(std::move(texture), texels);
}

u32 RetroFuturaGUI::GxTextures::CreateTile(const u32 width, const u32 height, std::span<const u8> grays, std::span<const u8> alphas, const bool isSmoothed)
{
    const uSize pixelCount { static_cast<uSize>(width) * height };

    if(0 == pixelCount || 0 != width % 8 || 0 != height % 4 || grays.size() < pixelCount)
        return 0;

    if(!alphas.empty() && alphas.size() < pixelCount)
        return 0;

    const u32
        format { static_cast<u32>(alphas.empty() ? GX_TF_I8 : GX_TF_IA8) },
        blockWidth { alphas.empty() ? 8u : 4u },
        blockHeight { 4 };
    const uSize byteCount { getByteCount(format, width, height) };
    Texture texture { ._Texels = allocate(byteCount), ._Format = format, ._Width = width, ._Height = height, ._IsSmoothed = isSmoothed };

    if(!texture._Texels)
        return 0;

    u8* target { texture._Texels.get() };

    for(uSize top { 0 }; top < height; top += blockHeight)
    {
        for(uSize left { 0 }; left < width; left += blockWidth)
        {
            for(uSize texel { 0 }; texel < blockWidth * blockHeight; ++texel)
            {
                const uSize pixel { (top + texel / blockWidth) * width + left + texel % blockWidth };

                if(!alphas.empty())
                    *target++ = alphas[pixel];

                *target++ = grays[pixel];
            }
        }
    }

    const u8* texels { texture._Texels.get() };
    DCFlushRange(texture._Texels.get(), byteCount);
    return add(std::move(texture), texels);
}

void RetroFuturaGUI::GxTextures::Delete(const u32 texture)
{
    Texture* target { find(texture) };

    if(!target)
        return;

    DeleteAfterFrame(std::move(target->_Texels));
    *target = Texture {};
}

void RetroFuturaGUI::GxTextures::DeleteAfterFrame(AlignedMemory&& memory)
{
    if(!memory)
        return;

    _deleted.push_back(std::move(memory));
}

RetroFuturaGUI::IntVector2 RetroFuturaGUI::GxTextures::GetSize(const u32 texture)
{
    const Texture* target { find(texture) };

    if(!target)
        return IntVector2(0);

    return target->_ShownSize;
}

bool RetroFuturaGUI::GxTextures::HasAlpha(const u32 texture)
{
    const Texture* target { find(texture) };

    if(!target)
        return false;

    return GX_TF_I8 != target->_Format && GX_TF_I4 != target->_Format;
}

bool RetroFuturaGUI::GxTextures::IsOpaque(const u32 texture)
{
    const Texture* target { find(texture) };

    if(!target)
        return false;

    return GX_TF_RGB5A3 != target->_Format && GX_TF_IA8 != target->_Format;
}

bool RetroFuturaGUI::GxTextures::IsRepeatable(const u32 texture)
{
    const Texture* target { find(texture) };

    if(!target)
        return false;

    return std::has_single_bit(target->_Width) && std::has_single_bit(target->_Height);
}

bool RetroFuturaGUI::GxTextures::Use(const u32 texture, const u8 map, const bool isRepeated, const bool isSmoothed)
{
    Texture* target { find(texture) };

    if(!target)
        return false;

    if(target->_IsPage)
        setPageFilter(*target, isSmoothed);
    else
    {
        const u8 wrap { static_cast<u8>(isRepeated ? GX_REPEAT : GX_CLAMP) };
        GX_InitTexObjWrapMode(&target->_Object, wrap, wrap);
    }

    load(target->_Object, map);
    return true;
}

bool RetroFuturaGUI::GxTextures::UseRamp(std::span<const GXColor> colors, const u8 map)
{
    if(colors.empty())
        return false;

    ColorRamp* ramp { findRamp(colors) };

    if(!ramp)
        return false;

    load(ramp->_Object, map);
    return true;
}

void RetroFuturaGUI::GxTextures::EndFrame()
{
    _deleted.clear();
    std::erase_if(_ramps, [](const std::unique_ptr<ColorRamp>& ramp) { return _keptFrameCount < _frame - ramp->_LastFrame; });
    ++_frame;
}

bool RetroFuturaGUI::GxTextures::IsSameColor(const GXColor& left, const GXColor& right)
{
    return left.r == right.r && left.g == right.g && left.b == right.b && left.a == right.a;
}

u32 RetroFuturaGUI::GxTextures::add(Texture&& texture, const u8* texels)
{
    if(!texels)
        return 0;

    if(IntVector2(0) == texture._ShownSize)
        texture._ShownSize = IntVector2(static_cast<i32>(texture._Width), static_cast<i32>(texture._Height));

    GX_InitTexObj(&texture._Object, const_cast<u8*>(texels), static_cast<u16>(texture._Width), static_cast<u16>(texture._Height), static_cast<u8>(texture._Format), GX_CLAMP, GX_CLAMP, 0 < texture._CopyCount ? GX_TRUE : GX_FALSE);
    const u8 filter { static_cast<u8>(texture._IsSmoothed ? GX_LINEAR : GX_NEAR) };

    if(0 < texture._CopyCount)
        GX_InitTexObjLOD(&texture._Object, GX_LIN_MIP_LIN, filter, 0.0f, static_cast<f32>(texture._CopyCount), 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1);
    else
        GX_InitTexObjFilterMode(&texture._Object, filter, filter);

    _areTexturesChanged = true;

    //A deleted one's number is given out again, as OpenGL does
    const auto unused { std::ranges::find(_textures, 0u, &Texture::_Width) };

    if(_textures.end() != unused)
    {
        *unused = std::move(texture);
        return static_cast<u32>(unused - _textures.begin()) + 1;
    }

    _textures.push_back(std::move(texture));
    return static_cast<u32>(_textures.size());
}

uSize RetroFuturaGUI::GxTextures::getByteCount(const u32 format, const u32 width, const u32 height)
{
    u32
        blockWidth { 4 },
        blockHeight { 4 };

    switch(format)
    {
        case GX_TF_I8:
        {
            blockWidth = 8;
        } break;
        case GX_TF_I4:
        case GX_TF_CMPR:
        {
            blockWidth = 8;
            blockHeight = 8;
        } break;
        case GX_TF_IA8:
        case GX_TF_RGB565:
        case GX_TF_RGB5A3:
        {
        } break;
        default:
            return 0;
    }

    return static_cast<uSize>((width + blockWidth - 1) / blockWidth) * ((height + blockHeight - 1) / blockHeight) * _blockSize;
}

RetroFuturaGUI::AlignedMemory RetroFuturaGUI::GxTextures::allocate(const uSize byteCount)
{
    AlignedMemory memory { AllocateAligned(byteCount) };

    if(!memory)
        std::println("ERROR::GX: no memory left for a texture of {} bytes", byteCount);

    return memory;
}

RetroFuturaGUI::GxTextures::Texture* RetroFuturaGUI::GxTextures::find(const u32 texture)
{
    if(0 == texture || _textures.size() < texture)
        return nullptr;

    if(0 == _textures[texture - 1]._Width)
        return nullptr;

    return &_textures[texture - 1];
}

void RetroFuturaGUI::GxTextures::setPageFilter(Texture& texture, const bool isSmoothed)
{
    const u8 filter { static_cast<u8>(texture._IsSmoothed || _isPictureSqueezed || isSmoothed ? GX_LINEAR : GX_NEAR) };
    GX_InitTexObjFilterMode(&texture._Object, filter, filter);
}

void RetroFuturaGUI::GxTextures::load(GXTexObj& texture, const u8 map)
{
    //GX keeps parts of textures in a memory of its own, which still holds the pixels from before
    if(_areTexturesChanged)
    {
        GX_InvalidateTexAll();
        _areTexturesChanged = false;
    }

    GX_LoadTexObj(&texture, map);
}

void RetroFuturaGUI::GxTextures::markChanged(Texture& texture)
{
    //Dolphin looks at a few pixels only to tell whether a texture changed (first 8 always among them. Counting in those
    //shows it every change). Each holds 0 to 3 of 255, too faint to see
    ++texture._ChangeCount;

    for(uSize x { 0 }; x < _pageBlockWidth; ++x)
        texture._Texels.get()[x] = static_cast<u8>(texture._ChangeCount >> 2 * x & 3);

    DCFlushRange(texture._Texels.get(), _blockSize);
}

RetroFuturaGUI::GxTextures::ColorRamp* RetroFuturaGUI::GxTextures::findRamp(std::span<const GXColor> colors)
{
    ColorRamp* oldest { nullptr };

    for(const std::unique_ptr<ColorRamp>& ramp : _ramps)
    {
        if(std::ranges::equal(ramp->_Colors, colors, IsSameColor))
        {
            ramp->_LastFrame = _frame;
            return ramp.get();
        }

        //One drawn in this frame can't change anymore. GX reads it later than this writes
        if(_frame != ramp->_LastFrame && (!oldest || _frame - oldest->_LastFrame < _frame - ramp->_LastFrame))
            oldest = ramp.get();
    }

    if(!oldest)
    {
        std::unique_ptr<ColorRamp> ramp { std::make_unique<ColorRamp>() };
        ramp->_Texels = allocate(_rampSize);

        if(!ramp->_Texels)
            return nullptr;

        GX_InitTexObj(&ramp->_Object, ramp->_Texels.get(), _rampWidth, _rampHeight, GX_TF_RGBA8, GX_REPEAT, GX_CLAMP, GX_FALSE);
        GX_InitTexObjFilterMode(&ramp->_Object, GX_LINEAR, GX_LINEAR);
        oldest = ramp.get();
        _ramps.push_back(std::move(ramp));
    }

    writeRamp(*oldest, colors);
    oldest->_LastFrame = _frame;
    return oldest;
}

void RetroFuturaGUI::GxTextures::writeRamp(ColorRamp& ramp, std::span<const GXColor> colors)
{
    ramp._Colors.assign(colors.begin(), colors.end());
    const uSize colorCount { colors.size() };
    u8* texels { ramp._Texels.get() };

    for(uSize x { 0 }; x < _rampWidth; ++x)
    {
        //Gradient.glsl's stops. Evenly spread, the last one running back into the first
        const f32 place { (static_cast<f32>(x) + 0.5f) / static_cast<f32>(_rampWidth) * static_cast<f32>(colorCount) };
        const uSize stop { std::min(static_cast<uSize>(place), colorCount - 1) };
        const f32 amount { place - static_cast<f32>(stop) };
        const GXColor
            & from { colors[stop] },
            & to { colors[(stop + 1) % colorCount] };
        const auto mix = [amount](const u8 first, const u8 second) { return static_cast<u8>(std::lround(std::lerp(static_cast<f32>(first), static_cast<f32>(second), amount))); };
        const GXColor color { .r = mix(from.r, to.r), .g = mix(from.g, to.g), .b = mix(from.b, to.b), .a = mix(from.a, to.a) };

        //GX_TF_RGBA8: blocks of 4 by 4 pixels, first alpha and red of all 16, then green and blue
        u8* block { texels + x / 4 * 64 };

        for(uSize y { 0 }; y < _rampHeight; ++y)
        {
            const u32 pixel { (y * 4 + x % 4) * 2 };
            block[pixel] = color.a;
            block[pixel + 1] = color.r;
            block[pixel + 32] = color.g;
            block[pixel + 33] = color.b;
        }
    }

    DCFlushRange(texels, _rampSize);
    _areTexturesChanged = true;
}

u16 RetroFuturaGUI::GxTextures::readU16(std::span<const u8> file, const uSize offset)
{
    return static_cast<u16>(file[offset] << 8 | file[offset + 1]);
}

u16 RetroFuturaGUI::GxTextures::toRgb565(const u8* pixel)
{
    return static_cast<u16>((pixel[0] * 31 + 127) / 255 << 11 | (pixel[1] * 63 + 127) / 255 << 5 | (pixel[2] * 31 + 127) / 255);
}

u16 RetroFuturaGUI::GxTextures::toRgb5a3(const u8* pixel)
{
    const u32 alpha { (pixel[3] * 7u + 127) / 255 };

    if(7 == alpha)
        return static_cast<u16>(0x8000 | (pixel[0] * 31 + 127) / 255 << 10 | (pixel[1] * 31 + 127) / 255 << 5 | (pixel[2] * 31 + 127) / 255);

    return static_cast<u16>(alpha << 12 | static_cast<u32>((pixel[0] * 15 + 127) / 255) << 8 | static_cast<u32>((pixel[1] * 15 + 127) / 255) << 4 | static_cast<u32>((pixel[2] * 15 + 127) / 255));
}