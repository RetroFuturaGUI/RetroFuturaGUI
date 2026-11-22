//SvgReader on any text. Its XML reader, path data, transforms, styles and colors
#include "FuzzSetup.hpp"
#include "SvgReader.hpp"
#include <cstdint>
#include <string_view>

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size)
{
    RetroFuturaGUI::SvgReader::Read(std::string_view(reinterpret_cast<const char*>(data), size));
    return 0;
}
