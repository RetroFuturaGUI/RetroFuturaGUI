/* What the shaders' modules do to a pixel's color as GX's color stages. The fill comes first, then the image under it, the
   raster, the fog and the mask over it, the wave it's cut down to and last how much of the pixel is covered.
   GX runs up to 16 stages per pixel and reads up to 8 textures at 8 places. A layer that doesn't fit anymore is left out
*/
#pragma once
#include "GxFill.hpp"
#include "GxTextures.hpp"
#include "IncludeHelper.hpp"
#include "Vector2.hpp"
#include "Vector4.hpp"
#include <array>
#include <gccore.h>
#include <span>
#include <vector>

namespace RetroFuturaGUI
{
    class GxLayers final
    {
    public:
        //Matrices the draw loads before Apply
        static constexpr u32
            _PositionMatrix { GX_TEXMTX0 }, //from the vertices to pixels around the middle of what is filled, or the first of one per corner
            _GradientMatrix { GX_TEXMTX5 }; //Apply loads this one itself

        /// @param size What the fill is laid over (pixels)
        explicit GxLayers(const Vector2& size);

        /// @brief Adds the glyphs' page, which the vertices give a place on in their first texture place
        /// @param isSmoothed Whether its pixels don't fall on the screen's, as hard ones would leave jagged edges then
        void AddPage(const u32 texture, const bool isSmoothed);

        /// @brief Adds the colors and what lies under and over them
        /// @param gradientSource Where the vertices hold their place along a radial or conic gradient, such as GX_TG_TEX0
        /// @param maskSource Where they hold the place the mask is laid by, GX_TG_POS for the one everything else is laid by
        void AddFill(const GxFill& fill, const u32 gradientSource, const u32 maskSource);

        /// @brief Adds how much of the pixel is covered by the glyphs' page if there is one. The vertices' alpha counts too, unless it is the same 255 everywhere
        void AddCoverage(const bool usesVertexAlpha);

        /// @brief Sets GX up to draw with the layers
        /// @return false when it can't, for lack of memory
        bool Apply() const;

        /// @brief Sets back what the draws without layers rely on
        static void Reset();

        /// @brief Frees fog and waves unused for a while. GX must have finished drawing.
        static void EndFrame();

    private:
        /// @brief One step of a pixel's color. By default it changes nothing. Each result is d + (1 - c) * a + c * b, or minus that
        struct Stage
        {
            u8
                _Place { GX_TEXCOORDNULL },
                _Map { GX_TEXMAP_NULL },
                _Channel { GX_COLORNULL };
            std::array<u8, 4>
                _Color { GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV },
                _Alpha { GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV };
            u8
                _ColorScale { GX_CS_SCALE_1 },
                _ColorTarget { GX_TEVPREV },
                _ColorConstant { GX_TEV_KCSEL_1 },
                _AlphaOperation { GX_TEV_ADD },
                _AlphaBias { GX_TB_ZERO },
                _AlphaScale { GX_CS_SCALE_1 },
                _AlphaTarget { GX_TEVPREV },
                _AlphaConstant { GX_TEV_KASEL_1 };
            bool _IsRedRead { false }; //the texture's red stands for all its channels
        };

        /// @brief A place on a texture, from what the vertices hold through one or two matrices
        struct Place
        {
            u32
                _Source { GX_TG_POS },
                _Matrix { _PositionMatrix };
            Mtx _Second {};
        };

        /// @brief A texture to read, or a row of colors when _Texture is 0
        struct Map
        {
            u32 _Texture { 0 };
            bool
                _IsRepeated { false },
                _IsSmoothed { false };
            const std::vector<GXColor>* _Colors { nullptr };
        };

        static constexpr uSize
            _maxStageCount { 16 },
            _maxPlaceCount { 8 },
            _maxMapCount { 8 },
            _constantCount { 4 };

        /// @brief What the layers so far take of GX. Copied to go back to before a layer that doesn't fit
        struct Usage
        {
            std::array<Stage, _maxStageCount> _Stages {};
            std::array<Place, _maxPlaceCount> _Places {};
            std::array<Map, _maxMapCount> _Maps {};
            std::array<GXColor, _constantCount> _Constants {}; //0: the color, 1 and 2: the raster's, 3: the raster's width and gain
            GXColor
                _FogColor {}, //its alpha is the fog's
                _PeakColor {}; //the glyph pulse's
            uSize
                _StageCount { 0 },
                _PlaceCount { 0 },
                _MapCount { 0 },
                _StageLimit { _maxStageCount - 2 }; //the coverage comes last
            bool _IsFull { false };
        };

        /// @brief A baked fog, found by what it was made of
        struct Fog
        {
            std::vector<f32> _Density {};
            f32 _Clearing { 0.0f };
            FogNoise _Noise {};
            u32
                _Texture { 0 },
                _LastFrame { 0 };
        };

        /// @brief A baked wave from one peak to the next, found by what it was made of
        struct Wave
        {
            GxWave _Settings {};
            f32 _AreaHeight { 0.0f }; //what the tile reaches over from top to bottom (pixels)
            u32
                _Texture { 0 },
                _LastFrame { 0 };
        };

        /// @brief A noise's cells on its tile. Its axes are turned so that no two layers of noise line up, and the tile still repeats without a seam
        struct NoiseLattice
        {
            i32
                _Across { 0 }, //the tile's lower edge leads this many cells to the right
                _Up { 0 }; //and this many upward
        };

        static constexpr u32
            _keptFrameCount { 60 },
            _insideSide { 64 },
            _patternSide { 64 },
            _stripeHeight { 4 },
            _detailSide { 128 },
            _maxFogSide { 256 },
            _firstFogSide { 64 },
            _minWaveSide { 8 },
            _maxWaveSide { 256 };
        static constexpr f32
            _fogCellsPerTile { 8.0f },
            _detailCellsPerTile { 16.0f };
        static constexpr std::array<NoiseLattice, 5> _fogLattices
        {{
            { ._Across = 8, ._Up = 1 },
            { ._Across = 13, ._Up = 10 },
            { ._Across = 9, ._Up = 31 },
            { ._Across = -23, ._Up = 60 },
            { ._Across = -107, ._Up = 69 }
        }};
        static constexpr NoiseLattice _detailLattice { ._Across = 16, ._Up = 1 };

        Vector2 _size { 0.0f };
        Usage _usage {};
        u8
            _pagePlace { GX_TEXCOORDNULL },
            _pageMap { GX_TEXMAP_NULL };

        static inline std::vector<GXColor>
            _colors {}, //kept between draws to save the allocations
            _widths {};
        static inline std::vector<Fog> _fogs {};
        static inline std::vector<Wave> _waves {};
        static inline u32 _frame { 0 };

        void addColors(const GxFill& fill, const u32 gradientSource);
        void addImage(const GxImage& image);
        void addPulse(const GxPulse& pulse);
        void addMask(const GxMask& mask, const u32 source);
        void addRaster(const GxRaster& raster);
        void addFog(const GxFog& fog);
        void addWave(const GxWave& wave);

        /// @brief Adds how much of the pixel the raster's elements cover, into the second register's alpha
        /// @param pattern The place and the map of the pattern's tile, which holds the distance from the element's middle
        /// @param isRedRead Reads the distance from the tile's gray instead of its alpha
        /// @param color Which of the raster's two colors it is for, 1 or 2
        /// @param mixesColors Mixes the raster's two colors by the tile's gray too, into the second register's color
        void addRasterCoverage(const u8 patternPlace, const u8 patternMap, const u8 widthPlace, const u8 widthMap, const f32 gain, const bool isRedRead, const uSize color, const bool mixesColors);

        /// @brief Lays a color over the one so far, as far as the second register's alpha says
        void blendOver(const u8 color, const u8 colorConstant);

        Stage& addStage();
        u8 addPlace(const Place& place);
        u8 addMap(const Map& map);

        /// @brief Adds a place that runs over an area around the middle, from 0 at its left and top to 1 at its right and bottom
        u8 addAreaPlace(const Vector2& area, const u32 source);

        /// @brief Adds what tells inside an area from outside, 255 and 0, with hard edges
        void addInside(const Vector2& area, const u32 source, u8* place, u8* map);

        /// @brief Goes back to before a layer that took too much
        void dropIfFull(const Usage& before);

    //Textures, each made at its first use
        static u32 getInsideTexture();
        static u32 getPatternTexture(const RasterPattern pattern);
        static u32 getFogDetailTexture(const FogNoise& noise);
        static u32 getFogTexture(const GxFog& fog);
        static u32 bakeFog(const GxFog& fog);
        static u32 getWaveTexture(const GxWave& wave, const f32 areaHeight);
        static u32 bakeWave(const GxWave& wave, const f32 areaHeight);

        /// @brief Returns the noise at a place on its tile, each from 0 to 1
        static f32 getNoise(const NoiseLattice& lattice, const f32 x, const f32 y, const NoiseSmoothing smoothing, const u32 seed);
        static f32 getRandom(const i32 cell, const u32 seed);

        static u8 toByte(const f32 value);
        static GXColor toGxColor(const Vector4& color);
    };
}