#pragma once
#include "ITexture.hpp"

#if defined(RFG_RENDERER_LIBOGC)
#include "AssetFiles.hpp"
#endif

#include <cstdint>
#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace RetroFuturaGUI
{
    enum class ImageFormat : i32
    {
        Unknown = -1,
        PNG = 0,
        JPG,
        JPEG = JPG,
        SVG
    };

    /// @brief An image decoded into memory without GL, so a worker thread can decode it and the thread holding the GL context
    ///        upload it: RGBA, 4 bytes a pixel, with straight alpha.
    struct DecodedImage
    {
        std::vector<u8> _Pixels {};
        IntVector2
            _Resolution { 0 },
            _SourceResolution { 0 }; //the image's own size, before it was scaled to fit; an SVG's is its document's
        bool _IsFlipped { false }; //the bottom row comes first, the way OpenGL samples a texture

#if defined(RFG_RENDERER_LIBOGC)
        LoadedFile _Converted {}; //the file of a picture Roux converted for GX. _Pixels stays empty then
#endif
    };

    /// @brief A texture loaded once from an image file and uploaded to the GPU: every format stb_image reads (PNG, JPG, BMP,
    ///        GIF's first frame, TGA, PSD, HDR, PIC, PNM) and SVG.
    class Texture final : public ITexture
    {
    public:
        /// @brief Loads a texture from disk and uploads it to the GPU. ResourceManager::GetTexture loads each file once for
        ///        every widget that shows it.
        /// @param path UTF-8.
        Texture(std::string_view path, const bool flipVertically = true);

        /// @brief Uploads an image decoded before, on whichever thread decoded it. Needs a GL context current.
        explicit Texture(DecodedImage&& image);
        Texture(const Texture&) = delete;
        Texture& operator=(const Texture&) = delete;
        Texture(Texture&& other) noexcept;
        Texture& operator=(Texture&& other) noexcept;
        ~Texture() override = default; // the GL objects are ITexture's

        /// @brief Decodes an image file into RGBA pixels without touching GL, so it may run on any thread. An SVG is told by
        ///        its extension. Never throws.
        /// @param maxSide When above 0, a raster image bigger than it is scaled down to fit inside a square that size, and an
        ///        SVG is drawn to fit it; otherwise both keep their own size.
        /// @return Nothing when the file can't be read or decoded, or is too big to: over 256 MB, or a picture over 64
        ///         megapixels, which an untrusted file can claim to be in a few bytes.
        static std::optional<DecodedImage> DecodeFile(const std::filesystem::path& path, const bool flipVertically, const i32 maxSide = 0);

        /// @brief Decodes an image held in memory, the cover art embedded in a song for instance, as DecodeFile does a file. An
        ///        SVG is told by its text. A picture over 64 megapixels is refused, as DecodeFile refuses it.
        static std::optional<DecodedImage> DecodeMemory(std::span<const u8> bytes, const bool flipVertically, const i32 maxSide = 0);

        /// @brief Scales RGBA pixels down so neither side is longer than maxSide, each pixel the average of the ones it covers,
        ///        weighted by their alpha so transparent pixels don't darken the edges
        static void ShrinkToFit(DecodedImage& image, const i32 maxSide);

        /// @brief Returns the number of color channels in the texture, 4: every image is uploaded as RGBA.
        i32 GetColorChannelCount() const;

        /// @brief Returns the raw pixel data - empty once uploaded, the GPU keeps the only copy.
        std::vector<u8>* GetTextureData();

        /// @brief Returns the filesystem path the texture was loaded from.
        std::string_view GetPath() const;

        /// @brief Sets a free-form type tag for the texture (e.g. "diffuse", "specular").
        void SetType(std::string_view type);

        /// @brief Returns the type tag of the texture.
        std::string_view GetType() const;

    private:
        /// @brief Takes over a decoded image's pixels and size, ready to upload.
        void takeImage(DecodedImage&& image);
        void uploadToGPU();

#if defined(RFG_RENDERER_LIBOGC)
        /// @brief The app's picture with the path, when Roux converted it for GX
        static std::optional<DecodedImage> findConverted(const std::filesystem::path& path);
#endif

        static std::optional<DecodedImage> decodeRaster(std::span<const u8> bytes, const bool flipVertically, const i32 maxSide);
        static std::optional<DecodedImage> decodeSvg(std::span<const u8> bytes, const bool flipVertically, const i32 maxSide);

        /// @brief The path's extension in lowercase ASCII, ".png".
        static std::string lowerExtension(const std::filesystem::path& path);

        /// @brief Returns whether the bytes start like an SVG document, after any byte order mark and white space.
        static bool looksLikeSvg(std::span<const u8> bytes);

        /// @brief Puts the bottom row first.
        static void flipRows(DecodedImage& image);

        /// @brief Returns whether a picture this size may be decoded: both sides above 0, and no more pixels than the limit.
        static bool isDecodableSize(const i64 width, const i64 height);

#if defined(RFG_RENDERER_LIBOGC)
        //a GameCube has 24 MB of memory for everything
        static constexpr i64 _maxDecodedPixels { 1024 * 1024 };
        static constexpr std::uintmax_t _maxFileBytes { 4 * 1024 * 1024 };
#else
        static constexpr i64 _maxDecodedPixels { 8192 * 8192 }; //256 MB as RGBA, more than a 50 megapixel photo
        static constexpr std::uintmax_t _maxFileBytes { 256 * 1024 * 1024 };
#endif

        ImageFormat _format { ImageFormat::Unknown };
        i32 _colorChannelCount { 0 };
        std::vector<u8> _texture {};

#if defined(RFG_RENDERER_LIBOGC)
        LoadedFile _converted {}; //as DecodedImage's. Empty once uploaded
#endif

        std::string
            _path {},
            _type {};
    };
}