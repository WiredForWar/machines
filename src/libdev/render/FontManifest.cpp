#include "render/FontManifest.hpp"
#include "render/Utf8.hpp"
#include "system/PathName.hpp"
#include "system/VFS.hpp"

#include <nlohmann/json.hpp>
#include "spdlog/spdlog.h"

#include <charconv>
#include <fstream>
#include <iterator>
#include <limits>

namespace FontManifestImpl
{
namespace
{

using Json = nlohmann::json;

// Characters are written "U+0041" rather than as numbers, so that a manifest reads as
// characters and a reviewer is never left deciding whether 128 meant decimal or hex.
std::optional<char32_t> parseCodepoint(std::string_view text)
{
    if (text.size() < 5 || text.substr(0, 2) != "U+")
        return {};

    const std::string_view digits = text.substr(2);
    if (digits.size() > 6)
        return {};

    std::uint32_t value{};
    const char* const begin = digits.data();
    const char* const end = begin + digits.size();
    const std::from_chars_result parsed = std::from_chars(begin, end, value, 16);
    if (parsed.ec != std::errc() || parsed.ptr != end)
        return {};

    if (!Ren::Unicode::isCodepoint(value))
        return {};

    return static_cast<char32_t>(value);
}

bool crossesSurrogates(char32_t first, char32_t last)
{
    return first < 0xD800 && last > 0xDFFF;
}

class ManifestReader
{
public:
    ManifestReader(Ren::FontManifest& manifest, std::string& error)
        : manifest_(manifest)
        , error_(error)
    {
    }

    bool readAtlas(const Json& atlas, std::size_t atlasIndex);

private:
    bool readRun(const Json& run, std::size_t atlasIndex, std::size_t& cell);
    bool readRange(const Json& range, std::size_t atlasIndex, std::size_t& cell);
    bool readList(const Json& list, std::size_t atlasIndex, std::size_t& cell);
    bool claim(char32_t codepoint, std::size_t atlasIndex, std::size_t cell);

    bool fail(std::string_view what);

    Ren::FontManifest& manifest_;
    std::string& error_;
};

bool ManifestReader::fail(std::string_view what)
{
    error_ = what;
    return false;
}

bool ManifestReader::claim(char32_t codepoint, std::size_t atlasIndex, std::size_t cell)
{
    const Ren::GlyphLocation location{ .atlas = atlasIndex, .cell = cell };
    if (!manifest_.glyphs.try_emplace(codepoint, location).second)
        return fail("two cells claim the same character");

    return true;
}

bool ManifestReader::readRange(const Json& range, std::size_t atlasIndex, std::size_t& cell)
{
    if (!range.is_array() || range.size() != 2 || !range[0].is_string() || !range[1].is_string())
        return fail("a range is two characters, first and last");

    const std::optional<char32_t> first = parseCodepoint(range[0].get<std::string>());
    const std::optional<char32_t> last = parseCodepoint(range[1].get<std::string>());
    if (!first.has_value() || !last.has_value())
        return fail("a character is written U+ followed by up to six hex digits");

    if (*last < *first)
        return fail("a range ends before it begins");

    if (crossesSurrogates(*first, *last))
        return fail("a range cannot include surrogates");

    for (char32_t codepoint = *first; codepoint <= *last; ++codepoint)
    {
        if (!claim(codepoint, atlasIndex, cell))
            return false;

        ++cell;
    }

    return true;
}

bool ManifestReader::readList(const Json& list, std::size_t atlasIndex, std::size_t& cell)
{
    if (!list.is_array())
        return fail("a list is an array of characters");

    for (const Json& entry : list)
    {
        // A null stands for a cell holding art that is not a character, so that the cells
        // after it still line up.
        if (entry.is_null())
        {
            ++cell;
            continue;
        }

        if (!entry.is_string())
            return fail("a list holds characters and nulls");

        const std::optional<char32_t> codepoint = parseCodepoint(entry.get<std::string>());
        if (!codepoint.has_value())
            return fail("a character is written U+ followed by up to six hex digits");

        if (!claim(*codepoint, atlasIndex, cell))
            return false;

        ++cell;
    }

    return true;
}

bool ManifestReader::readRun(const Json& run, std::size_t atlasIndex, std::size_t& cell)
{
    if (!run.is_object() || run.size() != 1)
        return fail("a run is one of skip, range or list");

    if (run.contains("skip"))
    {
        const Json& skip = run.at("skip");
        if (!skip.is_number_unsigned())
            return fail("skip counts cells");

        cell += skip.get<std::size_t>();
        return true;
    }

    if (run.contains("range"))
        return readRange(run.at("range"), atlasIndex, cell);

    if (run.contains("list"))
        return readList(run.at("list"), atlasIndex, cell);

    return fail("a run is one of skip, range or list");
}

bool ManifestReader::readAtlas(const Json& atlas, std::size_t atlasIndex)
{
    if (!atlas.is_object())
        return fail("an atlas is an object");

    // A font whose art is all in one image need not name it: it is the image the font was
    // asked for. Only once the art is cut up does each piece need naming.
    if (atlas.contains("file") && !atlas.at("file").is_string())
        return fail("an atlas names the file its art is in");

    if (!atlas.contains("map") || !atlas.at("map").is_array())
        return fail("an atlas maps its cells onto characters");

    std::size_t cell{};
    for (const Json& run : atlas.at("map"))
    {
        if (!readRun(run, atlasIndex, cell))
            return false;
    }

    manifest_.atlases.push_back({
        .file = atlas.contains("file") ? atlas.at("file").get<std::string>() : std::string(),
        .cellCount = cell,
    });
    return true;
}

} // namespace
} // namespace FontManifestImpl

namespace Ren
{

std::optional<FontManifest> parseFontManifest(std::string_view text, std::string* error)
{
    using namespace FontManifestImpl;

    std::string ignored;
    std::string& reported = error ? *error : ignored;
    reported.clear();

    // Comments are allowed. A manifest is a table of a couple of hundred cells that only a
    // human reading it against the art can check, and saying which cell a row starts at is
    // most of what makes that possible.
    const Json document = Json::parse(text, nullptr, false, true);
    if (document.is_discarded() || !document.is_object())
    {
        reported = "the manifest is not a JSON object";
        return {};
    }

    FontManifest manifest;

    if (!document.contains("name") || !document.at("name").is_string())
    {
        reported = "the manifest has no name";
        return {};
    }
    manifest.name = document.at("name").get<std::string>();

    if (document.contains("metrics"))
    {
        const Json& metrics = document.at("metrics");
        if (!metrics.is_object())
        {
            reported = "metrics is an object";
            return {};
        }

        const auto readMetric = [&metrics](const char* name, int& result) {
            const auto field = metrics.find(name);
            if (field == metrics.end())
                return true;

            if (!field->is_number_integer())
                return false;

            if (field->is_number_unsigned())
            {
                if (field->get<Json::number_unsigned_t>() > std::numeric_limits<int>::max())
                    return false;
            }
            else if (field->get<Json::number_integer_t>() < std::numeric_limits<int>::min())
                return false;

            result = field->get<int>();
            return true;
        };
        if (!readMetric("ascender", manifest.metrics.ascender)
            || !readMetric("descender", manifest.metrics.descender)
            || !readMetric("capHeight", manifest.metrics.capHeight))
        {
            reported = "font metrics must be integers in range";
            return {};
        }
    }

    if (!document.contains("atlases") || !document.at("atlases").is_array()
        || document.at("atlases").empty())
    {
        reported = "the manifest lists no atlases";
        return {};
    }

    ManifestReader reader(manifest, reported);
    const Json& atlases = document.at("atlases");
    for (std::size_t i = 0; i < atlases.size(); ++i)
    {
        if (!reader.readAtlas(atlases[i], i))
            return {};
    }

    return manifest;
}

std::string fontManifestPath(std::string_view atlasPath)
{
    std::string path(atlasPath);

    const std::size_t dot = path.find_last_of('.');
    const std::size_t lastSeparator = path.find_last_of("/\\");
    if (dot != std::string::npos && (lastSeparator == std::string::npos || dot > lastSeparator))
        path.erase(dot);

    constexpr std::string_view scaledSuffix{ "_2x" };
    if (path.size() > scaledSuffix.size() && path.compare(path.size() - scaledSuffix.size(), scaledSuffix.size(), scaledSuffix) == 0)
        path.erase(path.size() - scaledSuffix.size());

    path += ".json";
    return path;
}

std::string fontAtlasPath(std::string_view fontPath, std::string_view atlasFile)
{
    std::string path(fontPath);

    const std::size_t lastSeparator = path.find_last_of("/\\");
    const std::string directory
        = lastSeparator == std::string::npos ? std::string() : path.substr(0, lastSeparator + 1);

    // The scale is carried by the font's own name, and every atlas it draws from is at the
    // same one. Splice it in before the extension, where the art is named.
    std::string stem(atlasFile);
    std::string extension;
    const std::size_t dot = stem.find_last_of('.');
    if (dot != std::string::npos)
    {
        extension = stem.substr(dot);
        stem.erase(dot);
    }

    constexpr std::string_view scaledSuffix{ "_2x" };
    const std::size_t fontDot = path.find_last_of('.');
    const std::string fontStem = fontDot == std::string::npos ? path : path.substr(0, fontDot);
    const bool scaled = fontStem.size() > scaledSuffix.size()
        && fontStem.compare(fontStem.size() - scaledSuffix.size(), scaledSuffix.size(), scaledSuffix) == 0;

    return directory + stem + (scaled ? std::string(scaledSuffix) : std::string()) + extension;
}

std::optional<FontManifest> loadFontManifest(std::string_view atlasPath)
{
    const std::string path = System::findFile(fontManifestPath(atlasPath));
    if (! SysPathName::existsAsFile(path))
        return {};

    std::ifstream stream(path, std::ios::binary);
    if (! stream)
    {
        spdlog::warn("Font manifest {} cannot be opened", path);
        return {};
    }

    const std::string text((std::istreambuf_iterator<char>(stream)), std::istreambuf_iterator<char>());

    std::string error;
    std::optional<FontManifest> manifest = parseFontManifest(text, &error);
    if (! manifest.has_value())
        spdlog::warn("Font manifest {} is not usable: {}", path, error);

    return manifest;
}

} // namespace Ren
