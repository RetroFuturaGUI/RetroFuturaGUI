//SvgReader on any text. Its XML reader, path data, transforms, styles and colors, then SvgMeshBuilder on what it read: curves, stroke pieces, Clipper2's unions and earcut
#include "FuzzSetup.hpp"
#include "SvgMeshBuilder.hpp"
#include "SvgReader.hpp"
#include <cstdint>
#include <optional>
#include <string_view>

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    const std::optional<RetroFuturaGUI::SvgDrawing> drawing { RetroFuturaGUI::SvgReader::Read(std::string_view(reinterpret_cast<const char*>(data), size)) };

    if(!drawing)
        return 0;

    RetroFuturaGUI::SvgMeshBuilder::Build(*drawing, 1.0f);
    return 0;
}