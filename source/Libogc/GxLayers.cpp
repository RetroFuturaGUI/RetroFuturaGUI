#include "GxLayers.hpp"
#include "Math.hpp"
#include <algorithm>
#include <bit>
#include <cmath>
#include <numbers>

RetroFuturaGUI::GxLayers::GxLayers(const Vector2& size)
    : _size(size)
{
}

void RetroFuturaGUI::GxLayers::AddPage(const u32 texture, const bool isSmoothed)
{
    _pagePlace = addPlace(Place { ._Source = GX_TG_TEX0, ._Matrix = GX_IDENTITY });
    _pageMap = addMap(Map { ._Texture = texture, ._IsSmoothed = isSmoothed });
}

void RetroFuturaGUI::GxLayers::AddFill(const GxFill& fill, const u32 gradientSource, const u32 maskSource)
{
    if(fill._Colors.empty() || 0.0f >= _size._X || 0.0f >= _size._Y)
        return;

    //In the order of Plane.fs and Text.fs
    addColors(fill, gradientSource);
    addImage(fill._Image);
    addPulse(fill._Pulse);
    addRaster(fill._Raster);
    addFog(fill._Fog);
    addMask(fill._Mask, maskSource);
    addWave(fill._Wave);
}

void RetroFuturaGUI::GxLayers::AddCoverage(const bool usesVertexAlpha)
{
    _usage._StageLimit = _maxStageCount;

    if(GX_TEXMAP_NULL != _pageMap && 1 == _usage._StageCount && GX_TEXMAP_NULL == _usage._Stages.front()._Map)
    {
        //A plain color takes both at once
        Stage& color { _usage._Stages.front() };
        color._Place = _pagePlace;
        color._Map = _pageMap;
        color._Alpha = { GX_CA_ZERO, GX_CA_KONST, GX_CA_TEXA, GX_CA_ZERO };
    }
    else if(GX_TEXMAP_NULL != _pageMap)
    {
        Stage& page { addStage() };
        page._Place = _pagePlace;
        page._Map = _pageMap;
        page._Alpha = { GX_CA_ZERO, GX_CA_APREV, GX_CA_TEXA, GX_CA_ZERO };
    }

    if(!usesVertexAlpha)
        return;

    Stage& vertices { addStage() };
    vertices._Channel = GX_COLOR0A0;
    vertices._Alpha = { GX_CA_ZERO, GX_CA_APREV, GX_CA_RASA, GX_CA_ZERO };
}

bool RetroFuturaGUI::GxLayers::Apply() const
{
    if(0 == _usage._StageCount)
        return false;

    for(uSize index { 0 }; index < _usage._MapCount; ++index)
    {
        const Map& map { _usage._Maps[index] };

        if(!(map._Colors ? GxTextures::UseRamp(*map._Colors, static_cast<u8>(index)) : GxTextures::Use(map._Texture, static_cast<u8>(index), map._IsRepeated, map._IsSmoothed)))
            return false;
    }

    GX_SetNumTexGens(static_cast<u32>(_usage._PlaceCount));

    for(uSize index { 0 }; index < _usage._PlaceCount; ++index)
    {
        const Place& place { _usage._Places[index] };
        const u16 number { static_cast<u16>(GX_TEXCOORD0 + index) };

        if(GX_IDENTITY == place._Matrix)
        {
            GX_SetTexCoordGen(number, GX_TG_MTX2x4, place._Source, GX_IDENTITY);
            continue;
        }

        //The first matrix leads to pixels around the middle, or for a gradient's place is the only one that matters
        const u32 second { GX_DTTMTX0 + static_cast<u32>(index) * 3 };
        Mtx matrix {};
        guMtxCopy(const_cast<MtxP>(place._Second), matrix);

        if(_GradientMatrix == place._Matrix)
        {
            GX_LoadTexMtxImm(matrix, _GradientMatrix, GX_MTX3x4);
            GX_SetTexCoordGen(number, GX_TG_MTX3x4, place._Source, _GradientMatrix);
            continue;
        }

        GX_LoadTexMtxImm(matrix, second, GX_MTX3x4);
        GX_SetTexCoordGen2(number, GX_TG_MTX3x4, place._Source, place._Matrix, GX_FALSE, second);
    }

    for(uSize index { 0 }; index < _constantCount; ++index)
        GX_SetTevKColor(static_cast<u8>(GX_KCOLOR0 + index), _usage._Constants[index]);

    GX_SetTevColor(GX_TEVREG0, _usage._PeakColor); //the layers write only its alpha
    GX_SetTevColor(GX_TEVREG2, _usage._FogColor);
    GX_SetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_RED, GX_CH_RED, GX_CH_RED);
    GX_SetNumTevStages(static_cast<u8>(_usage._StageCount));

    for(uSize index { 0 }; index < _usage._StageCount; ++index)
    {
        const Stage& stage { _usage._Stages[index] };
        const u8 number { static_cast<u8>(GX_TEVSTAGE0 + index) };
        GX_SetTevOrder(number, stage._Place, stage._Map, stage._Channel);
        GX_SetTevColorIn(number, stage._Color[0], stage._Color[1], stage._Color[2], stage._Color[3]);
        GX_SetTevAlphaIn(number, stage._Alpha[0], stage._Alpha[1], stage._Alpha[2], stage._Alpha[3]);
        GX_SetTevColorOp(number, GX_TEV_ADD, GX_TB_ZERO, stage._ColorScale, GX_TRUE, stage._ColorTarget);
        GX_SetTevAlphaOp(number, stage._AlphaOperation, stage._AlphaBias, stage._AlphaScale, GX_TRUE, stage._AlphaTarget);
        GX_SetTevKColorSel(number, stage._ColorConstant);
        GX_SetTevKAlphaSel(number, stage._AlphaConstant);
        GX_SetTevSwapMode(number, GX_TEV_SWAP0, stage._IsRedRead ? GX_TEV_SWAP1 : GX_TEV_SWAP0);
    }

    return true;
}

void RetroFuturaGUI::GxLayers::Reset()
{
    for(uSize index { 0 }; index < _maxStageCount; ++index)
        GX_SetTevSwapMode(static_cast<u8>(GX_TEVSTAGE0 + index), GX_TEV_SWAP0, GX_TEV_SWAP0);
}

void RetroFuturaGUI::GxLayers::EndFrame()
{
    std::erase_if(_fogs, [](const Fog& fog)
    {
        if(_keptFrameCount >= _frame - fog._LastFrame)
            return false;

        GxTextures::Delete(fog._Texture);
        return true;
    });
    std::erase_if(_waves, [](const Wave& wave)
    {
        if(_keptFrameCount >= _frame - wave._LastFrame)
            return false;

        GxTextures::Delete(wave._Texture);
        return true;
    });
    ++_frame;
}

void RetroFuturaGUI::GxLayers::addColors(const GxFill& fill, const u32 gradientSource)
{
    if(FillType::Solid == fill._Type || 1 == fill._Colors.size())
    {
        _usage._Constants[0] = toGxColor(fill._Colors.front());
        Stage& stage { addStage() };
        stage._Color = { GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_KONST };
        stage._Alpha = { GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST };
        stage._ColorConstant = GX_TEV_KCSEL_K0;
        stage._AlphaConstant = GX_TEV_KASEL_K0_A;
        return;
    }

    _colors.clear();
    std::ranges::transform(fill._Colors, std::back_inserter(_colors), toGxColor);
    Place place { ._Source = gradientSource, ._Matrix = _GradientMatrix };

    if(FillType::LinearShift == fill._Type)
    {
        //LinearShift.glsl's formula
        const f32 angle { Math::DegreesToRadians(fill._Degree) };
        const Vector2 perPixel { Vector2(std::cos(angle), std::sin(angle)) * 0.5f / _size };
        place = Place { ._Second = { { perPixel._X, perPixel._Y, 0.0f, 0.25f + fill._Offset }, { 0.0f, 0.0f, 0.0f, 0.5f }, { 0.0f, 0.0f, 0.0f, 1.0f } } };
    }
    else
    {
        //The place comes multiplied by a second value, which GX divides by per pixel
        const f32 turn { FillType::ConicShift == fill._Type ? fill._Degree / 360.0f : 0.0f };
        const Mtx matrix { { 1.0f, fill._Offset + turn, 0.0f, 0.0f }, { 0.0f, 0.5f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f, 0.0f } };
        std::copy_n(&matrix[0][0], 12, &place._Second[0][0]);
    }

    Stage& stage { addStage() };
    stage._Place = addPlace(place);
    stage._Map = addMap(Map { ._Colors = &_colors });
    stage._Color = { GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC };
    stage._Alpha = { GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA };
}

void RetroFuturaGUI::GxLayers::addImage(const GxImage& image)
{
    if(0 == GxTextures::GetSize(image._Texture)._X)
        return;

    const Vector2 box { _size - 2.0f * Vector2(image._Padding) };

    if(0.0f >= box._X || 0.0f >= box._Y || 0.0f >= image._Coverage._X || 0.0f >= image._Coverage._Y)
        return;

    //Image.glsl's formula. The fill over the image, and only the fill where the image doesn't reach
    const Usage before { _usage };
    const bool isRepeated { image._IsRepeated && GxTextures::IsRepeatable(image._Texture) };
    const Vector2 shown { isRepeated ? box : box * Vector2::Minimum(image._Coverage, Vector2(1.0f)) };
    const u8
        place { addAreaPlace(box * image._Coverage, GX_TG_POS) },
        map { addMap(Map { ._Texture = image._Texture, ._IsRepeated = isRepeated }) },
        imageAlpha { static_cast<u8>(GxTextures::HasAlpha(image._Texture) ? GX_CA_TEXA : GX_CA_KONST) }; //1 for a gray one, whose alpha would be its gray

    if(shown._X >= _size._X - 1e-3f && shown._Y >= _size._Y - 1e-3f)
    {
        Stage& stage { addStage() };
        stage._Place = place;
        stage._Map = map;
        stage._Color = { GX_CC_TEXC, GX_CC_CPREV, GX_CC_APREV, GX_CC_ZERO };
        stage._Alpha = { imageAlpha, GX_CA_KONST, GX_CA_APREV, GX_CA_ZERO };
        dropIfFull(before);
        return;
    }

    u8
        insidePlace { GX_TEXCOORDNULL },
        insideMap { GX_TEXMAP_NULL };
    addInside(shown, GX_TG_POS, &insidePlace, &insideMap);

    //How much of the image shows through the fill
    Stage& through { addStage() };
    through._Place = insidePlace;
    through._Map = insideMap;
    through._Alpha = { GX_CA_TEXA, GX_CA_ZERO, GX_CA_APREV, GX_CA_ZERO };
    through._AlphaTarget = GX_TEVREG0;

    Stage& stage { addStage() };
    stage._Place = place;
    stage._Map = map;
    stage._Color = { GX_CC_CPREV, GX_CC_TEXC, GX_CC_A0, GX_CC_ZERO };
    stage._Alpha = { GX_CA_ZERO, imageAlpha, GX_CA_A0, GX_CA_APREV };
    dropIfFull(before);
}

void RetroFuturaGUI::GxLayers::addPulse(const GxPulse& pulse)
{
    if(0.0f >= pulse._PeakColor._A)
        return;

    //The vertices' color holds how far each glyph blends
    const Usage before { _usage };
    _usage._PeakColor = toGxColor(pulse._PeakColor);
    Stage& stage { addStage() };
    stage._Channel = GX_COLOR0A0;
    stage._Color = { GX_CC_CPREV, GX_CC_C0, GX_CC_RASC, GX_CC_ZERO };
    dropIfFull(before);
}

void RetroFuturaGUI::GxLayers::addMask(const GxMask& mask, const u32 source)
{
    if(0 == GxTextures::GetSize(mask._Texture)._X)
        return;

    if(0.0f >= mask._Coverage._X || 0.0f >= mask._Coverage._Y)
        return;

    //Mask.glsl's formulas. Where the mask doesn't reach it counts as white, or for shades as the gray that changes nothing
    const Usage before { _usage };
    const bool
        isRepeated { mask._IsRepeated && GxTextures::IsRepeatable(mask._Texture) },
        isShade { MaskMode::Shade == mask._Mode },
        isCovering { isRepeated || (1.0f <= mask._Coverage._X && 1.0f <= mask._Coverage._Y) };
    const u8
        place { addAreaPlace(_size * mask._Coverage, source) },
        map { addMap(Map { ._Texture = mask._Texture, ._IsRepeated = isRepeated }) };

    if(!isCovering)
    {
        u8
            insidePlace { GX_TEXCOORDNULL },
            insideMap { GX_TEXMAP_NULL };
        addInside(_size * Vector2::Minimum(mask._Coverage, Vector2(1.0f)), source, &insidePlace, &insideMap);
        Stage& inside { addStage() };
        inside._Place = insidePlace;
        inside._Map = insideMap;
        inside._Alpha = { GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA };
        inside._AlphaTarget = GX_TEVREG0;
    }

    Stage& gray { addStage() };
    gray._Place = place;
    gray._Map = map;
    gray._IsRedRead = true;

    if(!isShade)
    {
        if(isCovering)
        {
            gray._Alpha = { GX_CA_ZERO, GX_CA_APREV, GX_CA_TEXA, GX_CA_ZERO };
            dropIfFull(before);
            return;
        }

        gray._Alpha = { GX_CA_KONST, GX_CA_TEXA, GX_CA_A0, GX_CA_ZERO };
        gray._AlphaTarget = GX_TEVREG0;
        Stage& stage { addStage() };
        stage._Alpha = { GX_CA_ZERO, GX_CA_APREV, GX_CA_A0, GX_CA_ZERO };
        dropIfFull(before);
        return;
    }

    //The gray's lower half as what the color is multiplied by, and its upper half as how far it goes to white
    gray._ColorConstant = GX_TEV_KCSEL_1_2;
    gray._AlphaConstant = GX_TEV_KASEL_1_2;

    if(isCovering)
    {
        gray._Color = { GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC };
        gray._Alpha = { GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA };
    }
    else
    {
        gray._Color = { GX_CC_KONST, GX_CC_TEXC, GX_CC_A0, GX_CC_ZERO };
        gray._Alpha = { GX_CA_KONST, GX_CA_TEXA, GX_CA_A0, GX_CA_ZERO };
    }

    gray._ColorScale = GX_CS_SCALE_2;
    gray._ColorTarget = GX_TEVREG1;
    gray._AlphaBias = GX_TB_SUBHALF;
    gray._AlphaScale = GX_CS_SCALE_2;
    gray._AlphaTarget = GX_TEVREG1;

    Stage& darken { addStage() };
    darken._Color = { GX_CC_ZERO, GX_CC_CPREV, GX_CC_C1, GX_CC_ZERO };
    Stage& lighten { addStage() };
    lighten._Color = { GX_CC_CPREV, GX_CC_ONE, GX_CC_A1, GX_CC_ZERO };
    dropIfFull(before);
}

void RetroFuturaGUI::GxLayers::addRaster(const GxRaster& raster)
{
    if(raster._Widths.empty() || 0.0f >= raster._CellSize)
        return;

    const Usage before { _usage };
    const f32
        angle { Math::DegreesToRadians(raster._Degree) },
        cell { raster._CellSize },
        largest { std::max(std::ranges::max(raster._Widths), 0.0f) / cell };
    const Vector2
        direction { std::cos(angle), std::sin(angle) },
        cross { -direction._Y, direction._X };
    const bool isDotted { RasterPattern::Dotted == raster._Pattern };

    //How fast an element's coverage grows with how far inside its edge a pixel lies, both in cells. About a pixel wide, or as wide as a dot fades
    const f32 gain { std::clamp(isDotted ? 1.0f / std::max(largest * (1.0f - std::clamp(raster._DotTransparency, 0.0f, 1.0f)), 2.4f / cell) : cell * 0.25f, 1.0f, 32.0f) };

    //A width as the distance at which its coverage ends, halved to leave room for what goes past the cell
    const auto toWidth = [&](const f32 width)
    {
        const f32 relative { std::max(width, 0.0f) / cell };

        if(isDotted)
            return toByte(relative * 0.5f);

        //Elements that touch cover the seam between them wholly, as in Raster.glsl
        const f32 apart { std::clamp((1.0f - relative) * cell * 0.5f, 0.0f, 1.0f) };
        return toByte((relative + (1.0f - 0.5f * apart) / gain) * 0.5f);
    };

    const auto toPattern = [&](const Vector2& across, const Vector2& up, const f32 cellCount, const Vector2& start)
    {
        const f32 scale { 1.0f / (cell * cellCount) };
        return addPlace(Place { ._Second =
        {
            { across._X * scale, across._Y * scale, 0.0f, start._X },
            { up._X * scale, up._Y * scale, 0.0f, start._Y },
            { 0.0f, 0.0f, 0.0f, 1.0f }
        } });
    };

    //Whole cells of the way it has moved make no difference and GX has few digits for large places
    const f32 moved { std::fmod(raster._Offset / cell, 2.0f) };
    u8 patternPlace { GX_TEXCOORDNULL };

    if(isDotted)
        patternPlace = toPattern(Vector2(1.0f, 0.0f), Vector2(0.0f, 1.0f), 1.0f, std::fmod(raster._Offset / cell, 1024.0f) * direction + Vector2(0.5f));
    else if(RasterPattern::Grid == raster._Pattern)
        patternPlace = toPattern(direction, cross, 1.0f, Vector2(moved, 0.0f));
    else
        patternPlace = toPattern(direction, cross, 2.0f, Vector2(moved * 0.5f, 0.0f));

    const u8 patternMap { addMap(Map { ._Texture = getPatternTexture(raster._Pattern), ._IsRepeated = true }) };
    u8
        widthPlace { GX_TEXCOORDNULL },
        widthMap { GX_TEXMAP_NULL };
    _usage._Constants[1] = toGxColor(raster._Primary);
    _usage._Constants[2] = toGxColor(raster._Secondary);
    _usage._Constants[3].r = toWidth(raster._Widths.front());

    //Widths that differ run over the shape along the direction, as a row of grays
    if(!std::ranges::all_of(raster._Widths, [&](const f32 width) { return raster._Widths.front() == width; }))
    {
        _widths.clear();

        for(const f32 width : raster._Widths)
        {
            const u8 gray { toWidth(width) };
            _widths.push_back(GXColor { .r = gray, .g = gray, .b = gray, .a = gray });
        }

        //The row runs back into its first gray after the last so it ends at the last one's middle
        const f32
            reach { std::abs(direction._X) * _size._X + std::abs(direction._Y) * _size._Y },
            shown { static_cast<f32>(_widths.size() - 1) / static_cast<f32>(_widths.size()) },
            perPixel { shown / std::max(reach, 1e-4f) };
        widthPlace = addPlace(Place { ._Second =
        {
            { direction._X * perPixel, direction._Y * perPixel, 0.0f, 0.5f * shown },
            { 0.0f, 0.0f, 0.0f, 0.5f },
            { 0.0f, 0.0f, 0.0f, 1.0f }
        } });
        widthMap = addMap(Map { ._Colors = &_widths });
    }

    if(RasterPattern::Grid == raster._Pattern)
    {
        //The lines along the direction then those across it on top
        addRasterCoverage(patternPlace, patternMap, widthPlace, widthMap, gain, false, 2, false);
        blendOver(GX_CC_KONST, GX_TEV_KCSEL_K2);
        addRasterCoverage(patternPlace, patternMap, widthPlace, widthMap, gain, true, 1, false);
        blendOver(GX_CC_KONST, GX_TEV_KCSEL_K1);
        dropIfFull(before);
        return;
    }

    const bool mixesColors { RasterPattern::Checkered == raster._Pattern || RasterPattern::Striped == raster._Pattern };
    addRasterCoverage(patternPlace, patternMap, widthPlace, widthMap, gain, false, 1, mixesColors);

    if(mixesColors)
        blendOver(GX_CC_C1, GX_TEV_KCSEL_1);
    else
        blendOver(GX_CC_KONST, GX_TEV_KCSEL_K1);

    dropIfFull(before);
}

void RetroFuturaGUI::GxLayers::addRasterCoverage(const u8 patternPlace, const u8 patternMap, const u8 widthPlace, const u8 widthMap, const f32 gain, const bool isRedRead, const uSize color, const bool mixesColors)
{
    if(GX_TEXMAP_NULL != widthMap)
    {
        Stage& width { addStage() };
        width._Place = widthPlace;
        width._Map = widthMap;
        width._Alpha = { GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA };
        width._AlphaTarget = GX_TEVREG1;
    }

    //The width less the distance. Times the gain in up to three steps, as GX multiplies by 4 at most. Both are halved
    f32 left { gain * 2.0f };
    Stage& distance { addStage() };
    distance._Place = patternPlace;
    distance._Map = patternMap;
    distance._IsRedRead = isRedRead;
    distance._Alpha = { GX_CA_TEXA, GX_CA_ZERO, GX_CA_ZERO, static_cast<u8>(GX_TEXMAP_NULL == widthMap ? GX_CA_KONST : GX_CA_A1) };
    distance._AlphaConstant = GX_TEV_KASEL_K3_R;
    distance._AlphaOperation = GX_TEV_SUB;
    distance._AlphaTarget = GX_TEVREG1;

    if(4.0f < left)
    {
        distance._AlphaScale = GX_CS_SCALE_4;
        left *= 0.25f;
    }

    if(mixesColors)
    {
        distance._Color = { GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_KONST };
        distance._ColorConstant = GX_TEV_KCSEL_K2;
        distance._ColorTarget = GX_TEVREG1;
    }

    if(4.0f < left)
    {
        Stage& step { addStage() };
        step._Alpha = { GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A1 };
        step._AlphaScale = GX_CS_SCALE_4;
        step._AlphaTarget = GX_TEVREG1;
        left *= 0.25f;
    }

    _usage._Constants[3].a = toByte(left * 0.25f);
    Stage& last { addStage() };
    last._Alpha = { GX_CA_ZERO, GX_CA_A1, GX_CA_KONST, GX_CA_ZERO };
    last._AlphaConstant = GX_TEV_KASEL_K3_A;
    last._AlphaScale = GX_CS_SCALE_4;
    last._AlphaTarget = GX_TEVREG1;

    if(mixesColors)
    {
        last._Place = patternPlace;
        last._Map = patternMap;
        last._Color = { GX_CC_C1, GX_CC_KONST, GX_CC_TEXC, GX_CC_ZERO };
        last._ColorConstant = GX_TEV_KCSEL_K1;
        last._ColorTarget = GX_TEVREG1;
    }

    //The color's own alpha
    if(mixesColors && _usage._Constants[1].a != _usage._Constants[2].a)
    {
        Stage& first { addStage() };
        first._Place = patternPlace;
        first._Map = patternMap;
        first._IsRedRead = true;
        first._Alpha = { GX_CA_ZERO, GX_CA_KONST, GX_CA_TEXA, GX_CA_ZERO };
        first._AlphaConstant = GX_TEV_KASEL_K1_A;
        first._AlphaTarget = GX_TEVREG0;
        Stage& second { addStage() };
        second._Place = patternPlace;
        second._Map = patternMap;
        second._IsRedRead = true;
        second._Alpha = { GX_CA_KONST, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0 };
        second._AlphaConstant = GX_TEV_KASEL_K2_A;
        second._AlphaTarget = GX_TEVREG0;
        Stage& both { addStage() };
        both._Alpha = { GX_CA_ZERO, GX_CA_A1, GX_CA_A0, GX_CA_ZERO };
        both._AlphaTarget = GX_TEVREG1;
        return;
    }

    if(255 == _usage._Constants[color].a)
        return;

    Stage& alpha { addStage() };
    alpha._Alpha = { GX_CA_ZERO, GX_CA_A1, GX_CA_KONST, GX_CA_ZERO };
    alpha._AlphaConstant = static_cast<u8>(2 == color ? GX_TEV_KASEL_K2_A : GX_TEV_KASEL_K1_A);
    alpha._AlphaTarget = GX_TEVREG1;
}

void RetroFuturaGUI::GxLayers::blendOver(const u8 color, const u8 colorConstant)
{
    Stage& stage { addStage() };
    stage._Color = { GX_CC_CPREV, color, GX_CC_A1, GX_CC_ZERO };
    stage._ColorConstant = colorConstant;
    stage._Alpha = { GX_CA_APREV, GX_CA_KONST, GX_CA_A1, GX_CA_ZERO };
}

void RetroFuturaGUI::GxLayers::addFog(const GxFog& fog)
{
    if(fog._Density.empty() || 0.0f >= fog._Alpha)
        return;

    const u32
        cloud { getFogTexture(fog) },
        detail { getFogDetailTexture(fog._Noise) };

    if(0 == cloud || 0 == detail)
        return;

    const Usage before { _usage };
    const Vector2 drift { fog._Offset, fog._Offset * 0.6f }; //as Fog.glsl

    const auto toTile = [&](const f32 tileSize, const Vector2& moved)
    {
        const f32 scale { 1.0f / tileSize };
        return addPlace(Place { ._Second =
        {
            { scale, 0.0f, 0.0f, std::fmod(moved._X * scale, 1.0f) },
            { 0.0f, -scale, 0.0f, -std::fmod(moved._Y * scale, 1.0f) },
            { 0.0f, 0.0f, 0.0f, 1.0f }
        } });
    };

    _usage._FogColor = toGxColor(Vector4(0.85f, 0.88f, 0.92f, std::min(fog._Alpha, 1.0f)));

    Stage& density { addStage() };
    density._Place = toTile(std::max(fog._Noise._CellSize, 1.0f) * _fogCellsPerTile, drift);
    density._Map = addMap(Map { ._Texture = cloud, ._IsRepeated = true });
    density._Alpha = { GX_CA_ZERO, GX_CA_TEXA, GX_CA_A2, GX_CA_ZERO };
    density._AlphaTarget = GX_TEVREG1;

    Stage& shading { addStage() };
    shading._Place = toTile(std::max(fog._Noise._DetailCellSize, 1.0f) * _detailCellsPerTile, drift * 1.3f);
    shading._Map = addMap(Map { ._Texture = detail, ._IsRepeated = true });
    shading._Alpha = { GX_CA_ZERO, GX_CA_A1, GX_CA_TEXA, GX_CA_ZERO };
    shading._AlphaTarget = GX_TEVREG1;

    blendOver(GX_CC_C2, GX_TEV_KCSEL_1);
    dropIfFull(before);
}

void RetroFuturaGUI::GxLayers::addWave(const GxWave& wave)
{
    if(0.0f >= wave._Length)
        return;

    const f32 areaHeight { std::max(std::round(_size._Y), 1.0f) }; //whole pixels so a moving shape doesn't need a new tile every frame
    const u32 texture { getWaveTexture(wave, areaHeight) };

    if(0 == texture)
        return;

    //The tile holds one wave as high as the shape, and repeats along it
    const Usage before { _usage };
    Stage& stage { addStage() };
    stage._Place = addAreaPlace(Vector2(wave._Length, _size._Y), GX_TG_POS);
    stage._Map = addMap(Map { ._Texture = texture, ._IsRepeated = true });
    stage._Alpha = { GX_CA_ZERO, GX_CA_APREV, GX_CA_TEXA, GX_CA_ZERO };
    dropIfFull(before);
}

RetroFuturaGUI::GxLayers::Stage& RetroFuturaGUI::GxLayers::addStage()
{
    if(_usage._StageLimit <= _usage._StageCount)
    {
        _usage._IsFull = true;
        return _usage._Stages.back(); //written over again, as the layer is dropped
    }

    _usage._Stages[_usage._StageCount] = Stage {};
    return _usage._Stages[_usage._StageCount++];
}

u8 RetroFuturaGUI::GxLayers::addPlace(const Place& place)
{
    if(_maxPlaceCount <= _usage._PlaceCount)
    {
        _usage._IsFull = true;
        return GX_TEXCOORDNULL;
    }

    _usage._Places[_usage._PlaceCount] = place;
    return static_cast<u8>(GX_TEXCOORD0 + _usage._PlaceCount++);
}

u8 RetroFuturaGUI::GxLayers::addMap(const Map& map)
{
    if(_maxMapCount <= _usage._MapCount)
    {
        _usage._IsFull = true;
        return GX_TEXMAP_NULL;
    }

    _usage._Maps[_usage._MapCount] = map;
    return static_cast<u8>(GX_TEXMAP0 + _usage._MapCount++);
}

u8 RetroFuturaGUI::GxLayers::addAreaPlace(const Vector2& area, const u32 source)
{
    //The places on a texture run downward from its top row
    return addPlace(Place { ._Source = source, ._Second =
    {
        { 1.0f / area._X, 0.0f, 0.0f, 0.5f },
        { 0.0f, -1.0f / area._Y, 0.0f, 0.5f },
        { 0.0f, 0.0f, 0.0f, 1.0f }
    } });
}

void RetroFuturaGUI::GxLayers::addInside(const Vector2& area, const u32 source, u8* place, u8* map)
{
    if(!place)
        return;

    if(!map)
        return;

    //The texture has one empty pixel all around, so the area lies between those
    constexpr f32 shown { static_cast<f32>(_insideSide - 2) / static_cast<f32>(_insideSide) };
    *place = addAreaPlace(area / shown, source);
    *map = addMap(Map { ._Texture = getInsideTexture() });
}

void RetroFuturaGUI::GxLayers::dropIfFull(const Usage& before)
{
    if(_usage._IsFull)
        _usage = before;
}

u32 RetroFuturaGUI::GxLayers::getInsideTexture()
{
    static u32 texture { 0 };

    if(0 != texture)
        return texture;

    std::vector<u8> inside(_insideSide * _insideSide, 0);

    for(uSize y { 1 }; y + 1 < _insideSide; ++y)
        std::fill_n(inside.begin() + y * _insideSide + 1, _insideSide - 2, 255);

    texture = GxTextures::CreateTile(_insideSide, _insideSide, inside, {}, false);
    return texture;
}

u32 RetroFuturaGUI::GxLayers::getPatternTexture(const RasterPattern pattern)
{
    static std::array<u32, 4> textures {};
    u32& texture { textures[static_cast<uSize>(pattern) % textures.size()] };

    if(0 != texture)
        return texture;

    /* Alpha: half the distance from an element's middle, 1 at the cell's edge before halving
      Gray: which of the two colors, or
      the distance of the grid's other lines. The checkered and striped tiles hold two cells each way, the others one
    */
    const bool
        isPair { RasterPattern::Checkered == pattern || RasterPattern::Striped == pattern },
        isStriped { RasterPattern::Striped == pattern };
    const u32 height { isStriped ? _stripeHeight : _patternSide };
    const f32 cellCount { isPair ? 2.0f : 1.0f };
    std::vector<u8>
        grays(_patternSide * height, 0),
        alphas(_patternSide * height, 0);

    for(uSize y { 0 }; y < height; ++y)
    {
        for(uSize x { 0 }; x < _patternSide; ++x)
        {
            const f32
                across { (static_cast<f32>(x) + 0.5f) / static_cast<f32>(_patternSide) * cellCount },
                up { isStriped ? 0.5f : (static_cast<f32>(y) + 0.5f) / static_cast<f32>(height) * cellCount };
            const bool isSecondary { 1 == (static_cast<u32>(across) + static_cast<u32>(up)) % 2 };
            const Vector2 offset { std::abs(across - std::floor(across) - 0.5f), std::abs(up - std::floor(up) - 0.5f) };
            const uSize pixel { y * _patternSide + x };
            grays[pixel] = RasterPattern::Grid == pattern ? toByte(offset._X) : isPair && isSecondary ? 0 : 255;

            if(RasterPattern::Dotted == pattern)
                alphas[pixel] = toByte(offset.GetLength());
            else
                alphas[pixel] = toByte(RasterPattern::Grid == pattern ? offset._Y : std::max(offset._X, offset._Y));
        }
    }

    texture = GxTextures::CreateTile(_patternSide, height, grays, alphas, true);
    return texture;
}

u32 RetroFuturaGUI::GxLayers::getFogDetailTexture(const FogNoise& noise)
{
    //One for every smoothing and seed, though hardly any program uses more than one
    static FogNoise bakedNoise {};
    static u32 texture { 0 };

    if(0 != texture && bakedNoise._Smoothing == noise._Smoothing && bakedNoise._Seed == noise._Seed)
        return texture;

    std::vector<u8> shades(_detailSide * _detailSide, 0);

    for(uSize y { 0 }; y < _detailSide; ++y)
    {
        for(uSize x { 0 }; x < _detailSide; ++x)
            shades[y * _detailSide + x] = toByte(std::lerp(0.55f, 1.0f, getNoise(_detailLattice, (static_cast<f32>(x) + 0.5f) / _detailSide, (static_cast<f32>(y) + 0.5f) / _detailSide, noise._Smoothing, noise._Seed)));
    }

    GxTextures::Delete(texture);
    texture = GxTextures::CreateTile(_detailSide, _detailSide, shades, {}, true);
    bakedNoise = noise;
    return texture;
}

u32 RetroFuturaGUI::GxLayers::getFogTexture(const GxFog& fog)
{
    for(Fog& baked : _fogs)
    {
        if(baked._Clearing == fog._Clearing && baked._Noise._Smoothing == fog._Noise._Smoothing && baked._Noise._Seed == fog._Noise._Seed && std::ranges::equal(baked._Density, fog._Density))
        {
            baked._LastFrame = _frame;
            return baked._Texture;
        }
    }

    const u32 texture { bakeFog(fog) };
    _fogs.push_back(Fog { ._Density = std::vector<f32>(fog._Density.begin(), fog._Density.end()), ._Clearing = fog._Clearing, ._Noise = fog._Noise, ._Texture = texture, ._LastFrame = _frame });
    return texture;
}

u32 RetroFuturaGUI::GxLayers::bakeFog(const GxFog& fog)
{
    //Fog.glsl's formula. Each layer of finer noise is added at twice the size, so the coarse ones cost next to nothing
    const uSize layerCount { std::min(fog._Density.size(), _fogLattices.size()) };
    u32 side { _firstFogSide };
    std::vector<f32> sum(side * side, 0.0f);
    f32 weightSum { 0.0f };

    for(uSize layer { 0 }; layer < layerCount; ++layer)
    {
        if(0 < layer && _maxFogSide > side)
        {
            const u32 half { side };
            side *= 2;
            std::vector<f32> larger(side * side, 0.0f);

            for(uSize y { 0 }; y < side; ++y)
            {
                for(uSize x { 0 }; x < side; ++x)
                {
                    //Between the four nearest, past the edge from the other side
                    const u32
                        left { (x + side - 1) / 2 % half },
                        top { (y + side - 1) / 2 % half },
                        right { (left + 1) % half },
                        bottom { (top + 1) % half };
                    const f32
                        across { 0 == x % 2 ? 0.75f : 0.25f },
                        down { 0 == y % 2 ? 0.75f : 0.25f };
                    larger[y * side + x] = std::lerp(std::lerp(sum[top * half + left], sum[top * half + right], across), std::lerp(sum[bottom * half + left], sum[bottom * half + right], across), down);
                }
            }

            sum = std::move(larger);
        }

        const f32 weight { std::max(fog._Density[layer], 0.0f) };
        weightSum += weight;

        if(0.0f == weight)
            continue;

        for(uSize y { 0 }; y < side; ++y)
        {
            for(uSize x { 0 }; x < side; ++x)
                sum[y * side + x] += weight * getNoise(_fogLattices[layer], (static_cast<f32>(x) + 0.5f) / static_cast<f32>(side), (static_cast<f32>(y) + 0.5f) / static_cast<f32>(side), fog._Noise._Smoothing, fog._Noise._Seed + static_cast<u32>(layer) * 7919u);
        }
    }

    constexpr f32 band { 0.28f };
    const f32 threshold { std::clamp(fog._Clearing, 0.0f, 1.0f) };
    std::vector<u8> density(side * side, 0);

    for(uSize pixel { 0 }; pixel < density.size(); ++pixel)
    {
        const f32
            average { 1e-4f < weightSum ? sum[pixel] / weightSum : 0.0f },
            coverage { std::clamp((average - 0.5f) * 1.5f + 0.5f, 0.0f, 1.0f) },
            place { std::clamp((coverage - threshold + band) / (2.0f * band), 0.0f, 1.0f) };
        density[pixel] = toByte(place * place * (3.0f - 2.0f * place));
    }

    return GxTextures::CreateTile(side, side, density, {}, true);
}

u32 RetroFuturaGUI::GxLayers::getWaveTexture(const GxWave& wave, const f32 areaHeight)
{
    for(Wave& baked : _waves)
    {
        if(baked._AreaHeight == areaHeight && baked._Settings._Thickness == wave._Thickness && baked._Settings._Height == wave._Height && baked._Settings._Length == wave._Length)
        {
            baked._LastFrame = _frame;
            return baked._Texture;
        }
    }

    const u32 texture { bakeWave(wave, areaHeight) };
    _waves.push_back(Wave { ._Settings = wave, ._AreaHeight = areaHeight, ._Texture = texture, ._LastFrame = _frame });
    return texture;
}

u32 RetroFuturaGUI::GxLayers::bakeWave(const GxWave& wave, const f32 areaHeight)
{
    //At least a texel per pixel, and sides GX can repeat
    const auto toSide = [](const f32 pixels) { return std::bit_ceil(static_cast<u32>(std::clamp(std::ceil(pixels), static_cast<f32>(_minWaveSide), static_cast<f32>(_maxWaveSide)))); };
    const u32
        width { toSide(wave._Length) },
        height { toSide(areaHeight) };
    const f32 halfThickness { std::max(wave._Thickness, 0.0f) * 0.5f };
    std::vector<u8> coverage(width * height, 0);

    for(uSize x { 0 }; x < width; ++x)
    {
        //Wave.glsl's formula which widens the line where it's steep. Its hard edge is a soft one here
        const f32
            angle { ((static_cast<f32>(x) + 0.5f) / static_cast<f32>(width) - 0.5f) * 2.0f * std::numbers::pi_v<f32> },
            waveY { std::sin(angle) * wave._Height },
            edge { 1.0f + std::abs(std::cos(angle) * wave._Height * 2.0f * std::numbers::pi_v<f32> / wave._Length) };

        for(uSize y { 0 }; y < height; ++y)
        {
            const f32 pixelY { (0.5f - (static_cast<f32>(y) + 0.5f) / static_cast<f32>(height)) * areaHeight }; //the first row is the top one
            coverage[y * width + x] = toByte((halfThickness + edge - std::abs(pixelY - waveY)) / edge + 0.5f);
        }
    }

    return GxTextures::CreateTile(width, height, coverage, {}, true);
}

f32 RetroFuturaGUI::GxLayers::getNoise(const NoiseLattice& lattice, const f32 x, const f32 y, const NoiseSmoothing smoothing, const u32 seed)
{
    const f32
        across { x * static_cast<f32>(lattice._Across) - y * static_cast<f32>(lattice._Up) },
        up { x * static_cast<f32>(lattice._Up) + y * static_cast<f32>(lattice._Across) };
    const i32
        column { static_cast<i32>(std::floor(across)) },
        row { static_cast<i32>(std::floor(up)) },
        cellCount { lattice._Across * lattice._Across + lattice._Up * lattice._Up };

    //Numbers the tile's cells so that a cell and the one a tile further get the same. One step up is this many cells
    static i32
        steppedAcross { 0 },
        steppedUp { 0 },
        step { 0 };

    if(steppedAcross != lattice._Across || steppedUp != lattice._Up)
    {
        steppedAcross = lattice._Across;
        steppedUp = lattice._Up;
        step = 0;

        while(0 != (lattice._Across + step * lattice._Up) % cellCount)
            ++step;
    }

    const i32 cell { ((column + step * row) % cellCount + cellCount) % cellCount };
    f32
        right { across - static_cast<f32>(column) },
        top { up - static_cast<f32>(row) };

    if(NoiseSmoothing::Cubic == smoothing)
    {
        right = right * right * (3.0f - 2.0f * right);
        top = top * top * (3.0f - 2.0f * top);
    }
    else if(NoiseSmoothing::Quintic == smoothing)
    {
        right = right * right * right * (right * (right * 6.0f - 15.0f) + 10.0f);
        top = top * top * top * (top * (top * 6.0f - 15.0f) + 10.0f);
    }

    const f32
        lower { std::lerp(getRandom(cell, seed), getRandom((cell + 1) % cellCount, seed), right) },
        upper { std::lerp(getRandom((cell + step) % cellCount, seed), getRandom((cell + step + 1) % cellCount, seed), right) };
    return std::lerp(lower, upper, top);
}

f32 RetroFuturaGUI::GxLayers::getRandom(const i32 cell, const u32 seed)
{
    u32 value { static_cast<u32>(cell) * 0x9E3779B9u ^ seed * 0x85EBCA6Bu };
    value ^= value >> 16;
    value *= 0x7FEB352Du;
    value ^= value >> 15;
    value *= 0x846CA68Bu;
    value ^= value >> 16;
    return static_cast<f32>(value >> 8) / 16777215.0f;
}

u8 RetroFuturaGUI::GxLayers::toByte(const f32 value)
{
    return static_cast<u8>(std::lround(std::clamp(value, 0.0f, 1.0f) * 255.0f));
}

GXColor RetroFuturaGUI::GxLayers::toGxColor(const Vector4& color)
{
    return GXColor { .r = toByte(color._R), .g = toByte(color._G), .b = toByte(color._B), .a = toByte(color._A) };
}