#pragma once

#include "render/BmpFont.hpp"

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace Ren
{

// Which atlas of a font holds a character, and which cell of that atlas it is. Cells are
// ordinal: cell N is the Nth glyph the marker line separates, counting from the left.
struct GlyphLocation
{
    std::size_t atlas{};
    std::size_t cell{};
};

struct FontAtlas
{
    std::string file;

    // How many cells the manifest accounts for. The atlas is only the one the manifest
    // describes if the marker line separates exactly this many.
    std::size_t cellCount{};
};

// What a font is made of: the atlases holding its art, and the character each of their
// cells carries. A character the font does not have is simply absent.
struct FontManifest
{
    std::string name;
    BmpFontMetrics metrics;
    std::vector<FontAtlas> atlases;
    std::unordered_map<char32_t, GlyphLocation> glyphs;
};

// Parses manifest text. On failure returns nothing and, if error is not null, writes a
// sentence saying what is wrong with it.
//
// Cells are described in the order they are drawn, so the manifest reads down the atlas
// from its left edge: a run either names the characters its cells carry or says how many
// cells to pass over. Two runs may not claim the same character.
std::optional<FontManifest> parseFontManifest(std::string_view text, std::string* error);

// Where to look for the manifest describing an atlas. The character a cell carries is the
// same whatever size the art was drawn at, so one manifest serves every scale and a scaled
// atlas is described under its unscaled name.
std::string fontManifestPath(std::string_view atlasPath);

// Reads and parses the manifest for an atlas, if it has one. Returns nothing when there is
// no manifest to read, and when there is one that does not parse, having said so through
// the log.
std::optional<FontManifest> loadFontManifest(std::string_view atlasPath);

} // namespace Ren
