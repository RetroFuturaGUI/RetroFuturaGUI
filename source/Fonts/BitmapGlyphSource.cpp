#include "BitmapGlyphSource.hpp"
#include <algorithm>
#include <charconv>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <print>
#include <utility>
#include <stb_image.h>

RetroFuturaGUI::BitmapGlyphSource::BitmapGlyphSource(std::shared_ptr<const GlyphTable> table)
    : _table(std::move(table))
{}

std::unique_ptr<RetroFuturaGUI::BitmapGlyphSource> RetroFuturaGUI::BitmapGlyphSource::Open(std::string_view path)
{
    const std::string key { path };
    const auto shared { _sharedTables.find(key) };

    if(_sharedTables.end() != shared)
        return std::unique_ptr<BitmapGlyphSource>(new BitmapGlyphSource(shared->second));

    const std::shared_ptr<GlyphTable> table { std::make_shared<GlyphTable>() };
    const std::string problem { readTable(path, *table) };

    if(!problem.empty())
    {
        std::println("ERROR::BITMAPFONT: {}: {}", path, problem);
        return nullptr;
    }

    _sharedTables.emplace(key, table);
    return std::unique_ptr<BitmapGlyphSource>(new BitmapGlyphSource(table));
}

bool RetroFuturaGUI::BitmapGlyphSource::IsGlyphTable(std::string_view path)
{
    constexpr std::string_view extension { ".txt" };

    if(extension.size() > path.size())
        return false;

    return std::ranges::equal(path.substr(path.size() - extension.size()), extension, [](const char letter, const char wanted)
    {
        return wanted == ('A' <= letter && 'Z' >= letter ? static_cast<char>(letter - 'A' + 'a') : letter);
    });
}

const std::string& RetroFuturaGUI::BitmapGlyphSource::GetName() const
{
    return _table->_Name;
}

bool RetroFuturaGUI::BitmapGlyphSource::SetPixelSize(const f32)
{
    return true; //it only has the size it was baked at; Text scales its glyphs to the size asked for.
}

f32 RetroFuturaGUI::BitmapGlyphSource::GetPixelSize() const
{
    return static_cast<f32>(_table->_Size);
}

std::vector<f32> RetroFuturaGUI::BitmapGlyphSource::GetPixelSizes() const
{
    return { GetPixelSize() };
}

RetroFuturaGUI::FontMetrics RetroFuturaGUI::BitmapGlyphSource::GetMetrics() const
{
    return _table->_Metrics;
}

RetroFuturaGUI::GlyphFilter RetroFuturaGUI::BitmapGlyphSource::GetFilter() const
{
    return GlyphFilter::Nearest;
}

bool RetroFuturaGUI::BitmapGlyphSource::HasColorGlyphs() const
{
    return false;
}

bool RetroFuturaGUI::BitmapGlyphSource::HasGlyph(const u32 codePoint) const
{
    return _table->_Glyphs.contains(codePoint);
}

bool RetroFuturaGUI::BitmapGlyphSource::RenderGlyph(const u32 codePoint, GlyphBitmap* bitmap)
{
    if(!bitmap)
        return false;

    *bitmap = {};
    const auto found { _table->_Glyphs.find(codePoint) };

    if(_table->_Glyphs.end() == found)
    {
        renderMissingGlyph(*bitmap);
        return true;
    }

    const TableGlyph& glyph { found->second };
    bitmap->_Advance = static_cast<u32>(glyph._Advance);
    bitmap->_BearingX = glyph._BearingX;
    bitmap->_BearingY = glyph._BearingY;

    //A space has no picture, only its advance
    if(0 == glyph._Width || 0 == glyph._Height)
        return true;

    const Page& page { _table->_Pages[static_cast<uSize>(glyph._Page)] };
    bitmap->_Width = static_cast<u32>(glyph._Width);
    bitmap->_Height = static_cast<u32>(glyph._Height);
    bitmap->_Pixels.reserve(static_cast<uSize>(glyph._Width) * static_cast<uSize>(glyph._Height));

    for(i32 row = 0; row < glyph._Height; ++row)
    {
        const auto start { page._Pixels.begin() + static_cast<std::ptrdiff_t>(glyph._Y + row) * page._Width + glyph._X };
        bitmap->_Pixels.insert(bitmap->_Pixels.end(), start, start + glyph._Width);
    }

    return true;
}

bool RetroFuturaGUI::BitmapGlyphSource::RenderGlyphOutline(const u32, const f32, GlyphBitmap* bitmap)
{
    if(bitmap)
        *bitmap = {};

    return false; //there's no shape to stroke; FontManager grows the glyph's coverage instead.
}

bool RetroFuturaGUI::BitmapGlyphSource::Shape(std::u32string_view, const ShapeDirection, std::vector<ShapedGlyph>* glyphs)
{
    if(glyphs)
        glyphs->clear();

    return false;
}

bool RetroFuturaGUI::BitmapGlyphSource::RenderGlyphIndex(const u32, GlyphBitmap* bitmap)
{
    if(bitmap)
        *bitmap = {};

    return false;
}

bool RetroFuturaGUI::BitmapGlyphSource::RenderGlyphIndexOutline(const u32, const f32, GlyphBitmap* bitmap)
{
    if(bitmap)
        *bitmap = {};

    return false;
}

std::string RetroFuturaGUI::BitmapGlyphSource::readTable(std::string_view path, GlyphTable& table)
{
    const std::filesystem::path tablePath { std::u8string(path.begin(), path.end()) };
    std::vector<u8> file {};

    if(!readFile(tablePath, file))
        return "the glyph table can't be read.";

    std::string_view text { reinterpret_cast<const char*>(file.data()), file.size() };

    if(text.starts_with("\xEF\xBB\xBF"))
        text.remove_prefix(3); //the mark some editors put at the start of a UTF-8 file.

    if("FontCartographer 1" != takeLine(text))
        return "it isn't a glyph table: its first line isn't \"FontCartographer 1\".";

    i32
        pageCount { 0 },
        glyphCount { 0 };
    bool isAtGlyphs { false };
    uSize readGlyphsCount { 0 };

    for(uSize lineNumber = 2; !text.empty(); ++lineNumber)
    {
        const std::string_view line { takeLine(text) };

        if(line.empty() || line.starts_with('#'))
            continue;

        bool isRead { false };

        if(isAtGlyphs)
        {
            isRead = readGlyphLine(line, table);
            ++readGlyphsCount;
        }
        else
        {
            const uSize space { std::min(line.find(' '), line.size()) };
            const std::string_view name { line.substr(0, space) };
            std::string_view value { line.substr(std::min(space + 1, line.size())) };

            if("Pages" == name)
                isRead = takeNumber(value, pageCount);
            else if("Glyphs" == name)
                isRead = isAtGlyphs = takeNumber(value, glyphCount);
            else
                isRead = readHeaderLine(name, value, table);
        }

        if(!isRead)
            return "line " + std::to_string(lineNumber) + " is damaged: \"" + std::string(line.substr(0, 80)) + "\".";
    }

    if(table._Name.empty())
        return "it has no Name.";

    if(1 > table._Size || _maxSize < table._Size)
        return "it has no Size from 1 to " + std::to_string(_maxSize) + ".";

    if(!std::cmp_equal(pageCount, table._Pages.size()) || !std::cmp_equal(glyphCount, readGlyphsCount))
        return "it's cut off: it has fewer or more pages or glyphs than it says.";

    for(Page& page : table._Pages)
    {
        const std::u8string fileName { page._FileName.begin(), page._FileName.end() };

        if(!readFile(tablePath.parent_path() / fileName, file))
            return "its page " + page._FileName + " can't be read.";

        if(!unpackPage(file, table._Format, page))
            return "its page " + page._FileName + " isn't " + std::to_string(page._Width) + " x " + std::to_string(page._Height) + (PageFormat::I4 == table._Format ? " in I4." : " as a PNG.");
    }

    return {};
}

bool RetroFuturaGUI::BitmapGlyphSource::readHeaderLine(std::string_view name, std::string_view value, GlyphTable& table)
{
    i32 number { 0 };

    if("Name" == name)
    {
        table._Name = value;
        return true;
    }

    if("Size" == name)
        return takeNumber(value, table._Size);

    if("Format" == name)
    {
        table._Format = "I4" == value ? PageFormat::I4 : PageFormat::Png;
        return "I4" == value || value.starts_with("PNG");
    }

    if("Ascender" == name || "Descender" == name || "LineHeight" == name)
    {
        if(!takeNumber(value, number))
            return false;

        if(_maxSide < number || -_maxSide > number)
            return false;

        if("Ascender" == name)
            table._Metrics._Ascender = static_cast<f32>(number);
        else if("Descender" == name)
            table._Metrics._Descender = static_cast<f32>(-number); //the table's runs negative below the baseline
        else
            table._Metrics._LineHeight = static_cast<f32>(number);

        return true;
    }

    if("Page" != name)
        return true;

    Page page {};

    if(!takeNumber(value, number) || !std::cmp_equal(number, table._Pages.size()))
        return false;

    if(!takeNumber(value, page._Width) || !takeNumber(value, page._Height))
        return false;

    if(1 > page._Width || 1 > page._Height || _maxSide < page._Width || _maxSide < page._Height)
        return false;

    if(!value.starts_with(' '))
        return false;

    //Only a file beside the table, so a table can't have files read from elsewhere
    page._FileName = value.substr(1);

    if(page._FileName.empty() || std::string::npos != page._FileName.find_first_of("/\\:"))
        return false;

    table._Pages.push_back(std::move(page));
    return true;
}

bool RetroFuturaGUI::BitmapGlyphSource::readGlyphLine(std::string_view line, GlyphTable& table)
{
    //The code is the glyph's in the font's encoding. Text is Unicode here, so glyphs are found by their code point
    i32
        code { 0 },
        codePoint { 0 };
    TableGlyph glyph {};

    for(i32* number : { &code, &codePoint, &glyph._Page, &glyph._X, &glyph._Y, &glyph._Width, &glyph._Height, &glyph._BearingX, &glyph._BearingY, &glyph._Advance })
        if(!takeNumber(line, *number))
            return false;

    if(0 > codePoint || 0 > glyph._Width || 0 > glyph._Height || 0 > glyph._Advance)
        return false;

    if(_maxSide < glyph._Advance || _maxSide < std::abs(static_cast<i64>(glyph._BearingX)) || _maxSide < std::abs(static_cast<i64>(glyph._BearingY)))
        return false;

    if(0 < glyph._Width && 0 < glyph._Height)
    {
        if(0 > glyph._Page || std::cmp_less_equal(table._Pages.size(), glyph._Page))
            return false;

        const Page& page { table._Pages[static_cast<uSize>(glyph._Page)] };

        if(0 > glyph._X || 0 > glyph._Y || page._Width < glyph._Width || page._Height < glyph._Height)
            return false;

        if(page._Width - glyph._Width < glyph._X || page._Height - glyph._Height < glyph._Y)
            return false;
    }

    //Two codes of an encoding may stand for one character, drawn alike
    table._Glyphs.try_emplace(static_cast<u32>(codePoint), glyph);
    return true;
}

bool RetroFuturaGUI::BitmapGlyphSource::unpackPage(const std::vector<u8>& file, const PageFormat format, Page& page)
{
    return PageFormat::I4 == format ? unpackI4(file, page) : unpackPng(file, page);
}

bool RetroFuturaGUI::BitmapGlyphSource::unpackI4(const std::vector<u8>& file, Page& page)
{
    if(0 != page._Width % _tileSide || 0 != page._Height % _tileSide)
        return false;

    const uSize width { static_cast<uSize>(page._Width) };

    if(width * static_cast<uSize>(page._Height) / 2 != file.size())
        return false;

    page._Pixels.resize(file.size() * 2);
    uSize byte { 0 };

    for(i32 tileY = 0; tileY < page._Height; tileY += _tileSide)
        for(i32 tileX = 0; tileX < page._Width; tileX += _tileSide)
            for(i32 y = tileY; y < tileY + _tileSide; ++y)
                for(i32 x = tileX; x < tileX + _tileSide; x += 2)
                {
                    const uSize left { static_cast<uSize>(y) * width + static_cast<uSize>(x) };
                    page._Pixels[left] = static_cast<u8>((file[byte] >> 4) * 17); //16 levels spread over 0 to 255.
                    page._Pixels[left + 1] = static_cast<u8>((file[byte] & 0x0F) * 17);
                    ++byte;
                }

    return true;
}

bool RetroFuturaGUI::BitmapGlyphSource::unpackPng(const std::vector<u8>& file, Page& page)
{
    i32
        width { 0 },
        height { 0 },
        channelCount { 0 };

    //The size the picture says, checked before anything is unpacked
    if(!stbi_info_from_memory(file.data(), static_cast<i32>(file.size()), &width, &height, &channelCount))
        return false;

    if(page._Width != width || page._Height != height)
        return false;

    u8* decoded { stbi_load_from_memory(file.data(), static_cast<i32>(file.size()), &width, &height, &channelCount, 1) };

    if(!decoded)
        return false;

    page._Pixels.assign(decoded, decoded + static_cast<uSize>(width) * static_cast<uSize>(height));
    stbi_image_free(decoded);
    return true;
}

bool RetroFuturaGUI::BitmapGlyphSource::readFile(const std::filesystem::path& path, std::vector<u8>& bytes)
{
    std::error_code error {};
    const std::uintmax_t size { std::filesystem::file_size(path, error) };

    if(error || 0 == size || _maxFileBytes < size)
        return false;

    std::ifstream file { path, std::ios::binary };

    if(!file)
        return false;

    bytes.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    return !bytes.empty();
}

std::string_view RetroFuturaGUI::BitmapGlyphSource::takeLine(std::string_view& text)
{
    const uSize end { std::min(text.find('\n'), text.size()) };
    std::string_view line { text.substr(0, end) };
    text.remove_prefix(std::min(end + 1, text.size()));

    if(line.ends_with('\r'))
        line.remove_suffix(1);

    return line;
}

bool RetroFuturaGUI::BitmapGlyphSource::takeNumber(std::string_view& text, i32& number)
{
    text.remove_prefix(std::min(text.find_first_not_of(' '), text.size()));
    const auto [end, error] { std::from_chars(text.data(), text.data() + text.size(), number) };

    if(std::errc {} != error)
        return false;

    text.remove_prefix(static_cast<uSize>(end - text.data()));
    return text.empty() || text.starts_with(' ');
}

void RetroFuturaGUI::BitmapGlyphSource::renderMissingGlyph(GlyphBitmap& bitmap) const
{
    const u32
        width { static_cast<u32>(std::max(3, _table->_Size / 2)) },
        height { static_cast<u32>(std::max(3, _table->_Size * 3 / 4)) };

    bitmap._Width = width;
    bitmap._Height = height;
    bitmap._Advance = width + 2;
    bitmap._BearingX = 1;
    bitmap._BearingY = static_cast<i32>(height);
    bitmap._Pixels.assign(static_cast<uSize>(width) * height, 0);

    for(u32 y = 0; y < height; ++y)
        for(u32 x = 0; x < width; ++x)
            if(0 == x || 0 == y || width - 1 == x || height - 1 == y)
                bitmap._Pixels[static_cast<uSize>(y) * width + x] = 255;
}
