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

// Inks are written "#RRGGBB", the spelling every other colour in this project's data uses.
std::optional<Ren::FontInk> parseInk(std::string_view text)
{
    if (text.size() != 7 || text[0] != '#')
        return {};

    unsigned int value{};
    const char* const begin = text.data() + 1;
    const char* const end = text.data() + text.size();
    const std::from_chars_result parsed = std::from_chars(begin, end, value, 16);
    if (parsed.ec != std::errc() || parsed.ptr != end)
        return {};

    return Ren::FontInk{
        .red = static_cast<unsigned char>(value >> 16),
        .green = static_cast<unsigned char>((value >> 8) & 0xFF),
        .blue = static_cast<unsigned char>(value & 0xFF),
    };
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

// The second ink, which does not run down the character.
bool readAccent(const Json& source, Ren::FontPalette& into, std::string& trouble)
{
    if (!source.contains("accent"))
        return true;

    into.accent = source.at("accent").is_string()
        ? parseInk(source.at("accent").get<std::string>())
        : std::optional<Ren::FontInk>();

    if (!into.accent.has_value())
    {
        trouble = "an accent is one ink, written #RRGGBB";
        return false;
    }

    return true;
}

// One palette, either the font's own or an override for a few characters. Either "stops",
// for ink that does not change evenly, or "from" and "to"; naming one of those means flat.
bool readOnePalette(const Json& source, Ren::FontPalette& into, std::string& trouble)
{
    if (!source.is_object())
    {
        trouble = "a palette is an object";
        return false;
    }

    const auto ink = [&](const char* field) -> std::optional<Ren::FontInk> {
        if (!source.contains(field) || !source.at(field).is_string())
            return {};

        return parseInk(source.at(field).get<std::string>());
    };

    into.stops.clear();

    if (source.contains("stops"))
    {
        // Art whose ink does not change evenly down a character. Positions are fractions,
        // so one palette serves every scale the art is drawn at.
        if (!source.at("stops").is_array() || source.at("stops").size() < 2)
        {
            trouble = "stops are at least two inks, each at a place down the character";
            return false;
        }

        double previous = -1.0;
        for (const Json& stop : source.at("stops"))
        {
            if (!stop.is_array() || stop.size() != 2 || !stop[0].is_number() || !stop[1].is_string())
            {
                trouble = "a stop is a place down the character and an ink";
                return false;
            }

            const double at = stop[0].get<double>();
            const std::optional<Ren::FontInk> colour = parseInk(stop[1].get<std::string>());
            if (!colour.has_value() || at < 0.0 || at > 1.0 || at <= previous)
            {
                trouble = "stops run from 0 to 1 down the character, in order";
                return false;
            }

            into.stops.push_back({ .at = at, .ink = *colour });
            previous = at;
        }

        return readAccent(source, into, trouble);
    }

    const std::optional<Ren::FontInk> from = ink("from");
    const std::optional<Ren::FontInk> to = ink("to");
    if (!from.has_value() && !to.has_value())
    {
        trouble = "a palette runs from one ink to another, each written #RRGGBB";
        return false;
    }

    // Naming one end means a flat colour: the run has a single stop.
    into.stops.push_back({ .at = 0.0, .ink = from.has_value() ? *from : *to });
    if (to.has_value() && from.has_value() && *to != *from)
        into.stops.push_back({ .at = 1.0, .ink = *to });
    else if (to.has_value() && !from.has_value())
        into.stops.push_back({ .at = 1.0, .ink = *to });

    return readAccent(source, into, trouble);
}

// The font's palette, and any characters inked differently from the rest.
bool readPalette(const Json& source, Ren::FontManifest& manifest, std::string& trouble)
{
    Ren::FontPalette base;
    if (!readOnePalette(source, base, trouble))
        return false;

    manifest.palette = base;

    if (const auto colourIcons = source.find("colourIcons"); colourIcons != source.end())
    {
        if (!colourIcons->is_boolean())
        {
            trouble = "colourIcons must be a boolean";
            return false;
        }
        manifest.colourIcons = colourIcons->get<bool>();
    }

    if (!source.contains("overrides"))
        return true;

    if (!source.at("overrides").is_array())
    {
        trouble = "overrides are an array";
        return false;
    }

    for (const Json& entry : source.at("overrides"))
    {
        if (!entry.is_object() || !entry.contains("range") || !entry.at("range").is_array()
            || entry.at("range").size() != 2)
        {
            trouble = "an override names the range of characters it inks";
            return false;
        }

        const std::optional<char32_t> first = parseCodepoint(entry.at("range")[0].is_string()
            ? entry.at("range")[0].get<std::string>() : std::string());
        const std::optional<char32_t> last = parseCodepoint(entry.at("range")[1].is_string()
            ? entry.at("range")[1].get<std::string>() : std::string());
        if (!first.has_value() || !last.has_value() || *last < *first
            || crossesSurrogates(*first, *last))
        {
            trouble = "an override names the range of characters it inks";
            return false;
        }

        Ren::FontPalette painted = base;
        if (!readOnePalette(entry, painted, trouble))
            return false;

        for (char32_t codepoint = *first; codepoint <= *last; ++codepoint)
            manifest.paletteOverrides[codepoint] = painted;
    }

    return true;
}

} // namespace
} // namespace FontManifestImpl

namespace Ren
{

FontInk FontPalette::at(double howFarDown) const
{
    if (stops.empty())
        return {};

    if (howFarDown <= stops.front().at)
        return stops.front().ink;

    for (std::size_t i = 1; i != stops.size(); ++i)
    {
        if (howFarDown > stops[i].at)
            continue;

        const FontStop& from = stops[i - 1];
        const FontStop& to = stops[i];
        const double span = to.at - from.at;
        const double howFar = span > 0.0 ? (howFarDown - from.at) / span : 0.0;

        const auto mixed = [howFar](unsigned char a, unsigned char b) {
            return static_cast<unsigned char>(a + (b - a) * howFar + 0.5);
        };

        return FontInk{
            .red = mixed(from.ink.red, to.ink.red),
            .green = mixed(from.ink.green, to.ink.green),
            .blue = mixed(from.ink.blue, to.ink.blue),
        };
    }

    return stops.back().ink;
}

namespace
{

std::optional<FontManifest> parseFontManifestText(
    std::string_view text, std::string* error, bool isFragment)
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

    if (isFragment
        && (document.contains("name") || document.contains("metrics") || document.contains("palette")))
    {
        reported = "an atlas fragment only describes atlases";
        return {};
    }

    if (!isFragment)
    {
        const auto name = document.find("name");
        if (name == document.end() || !name->is_string())
        {
            reported = "the manifest has no name";
            return {};
        }
        manifest.name = name->get<std::string>();
    }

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

    if (document.contains("palette"))
    {
        std::string trouble;
        if (!readPalette(document.at("palette"), manifest, trouble))
        {
            reported = trouble;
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

} // namespace

std::optional<FontManifest> parseFontManifest(std::string_view text, std::string* error)
{
    return parseFontManifestText(text, error, false);
}

std::optional<FontManifest> parseFontManifestFragment(std::string_view text, std::string* error)
{
    return parseFontManifestText(text, error, true);
}

namespace
{

// How long the "_2x" on the end of a name is, or nothing if it has none. Art is drawn at
// several sizes and the suffix says which, so a name is only understood once it is taken
// off. Any single digit: there are 3x and 4x sets too.
std::size_t scaleSuffixLength(std::string_view stem)
{
    constexpr std::size_t length = 3;
    if (stem.size() <= length)
        return 0;

    const std::string_view tail = stem.substr(stem.size() - length);

    return tail[0] == '_' && tail[1] >= '1' && tail[1] <= '9' && tail[2] == 'x' ? length : 0;
}

// A path without its extension, leaving a dot in a directory name alone.
std::string stemOf(std::string_view path)
{
    const std::size_t dot = path.find_last_of('.');
    const std::size_t lastSeparator = path.find_last_of("/\\");
    if (dot == std::string_view::npos || (lastSeparator != std::string_view::npos && dot < lastSeparator))
        return std::string(path);

    return std::string(path.substr(0, dot));
}

} // namespace

std::string fontManifestPath(std::string_view atlasPath)
{
    std::string stem = stemOf(atlasPath);
    stem.erase(stem.size() - scaleSuffixLength(stem));

    return stem + ".json";
}

std::string fontAtlasPath(std::string_view fontPath, std::string_view atlasFile)
{
    const std::size_t lastSeparator = fontPath.find_last_of("/\\");
    const std::string directory = lastSeparator == std::string_view::npos
        ? std::string()
        : std::string(fontPath.substr(0, lastSeparator + 1));

    // The scale is carried by the font's own name, and every image it draws from is at the
    // same one. Splice it in before the extension, where the art is named.
    const std::string fontStem = stemOf(fontPath);
    const std::string scale
        = fontStem.substr(fontStem.size() - scaleSuffixLength(fontStem));

    const std::string atlasStem = stemOf(atlasFile);
    const std::string extension = std::string(atlasFile.substr(atlasStem.size()));

    return directory + atlasStem + scale + extension;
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
