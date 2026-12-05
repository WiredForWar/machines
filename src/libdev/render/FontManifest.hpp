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
    // The image this atlas's art is in, named relative to the manifest. Empty means the
    // image the font itself was loaded from, which is what a font whose art is all in one
    // file has always meant.
    std::string file;

    // How many cells the manifest accounts for. The atlas is only the one the manifest
    // describes if the marker line separates exactly this many.
    std::size_t cellCount{};
};

// One ink, as the art stores it.
struct FontInk
{
    unsigned char red{};
    unsigned char green{};
    unsigned char blue{};

    bool operator==(const FontInk&) const = default;
};

// An ink, and how far down a character it is reached: 0 at the top row, 1 at the bottom.
struct FontStop
{
    double at{};
    FontInk ink;
};

// How a character is inked, for art drawn as a shape with the colour put on at load.
//
// The body is a run of stops down the character, and a row takes the ink mixed between the
// two it falls between. Two stops are a plain gradient and one is a flat colour; more than
// two are for art whose ink does not change evenly, which the green font's does not.
// Positions are fractions rather than rows so that one palette serves every scale.
//
// The accent is a second ink that does not run at all, for the highlight some fonts carry.
struct FontPalette
{
    std::vector<FontStop> stops;
    std::optional<FontInk> accent;

    // The ink this far down a character.
    FontInk at(double howFarDown) const;
};

// What a font is made of: the atlases holding its art, the character each of their cells
// carries, and how those characters are inked. A character the font does not have is
// simply absent.
struct FontManifest
{
    std::string name;
    BmpFontMetrics metrics;
    std::vector<FontAtlas> atlases;
    std::unordered_map<char32_t, GlyphLocation> glyphs;

    // Absent when the art is already in the colours it should appear in, which is every
    // font whose atlas was drawn rather than generated.
    std::optional<FontPalette> palette;
    bool colourIcons = false;

    // Characters inked differently from the rest: the prompt font's digits are one flat
    // colour where its letters run the gradient.
    std::unordered_map<char32_t, FontPalette> paletteOverrides;
};

// Parses manifest text. On failure returns nothing and, if error is not null, writes a
// sentence saying what is wrong with it.
//
// Cells are described in the order they are drawn, so the manifest reads down the atlas
// from its left edge: a run either names the characters its cells carry or says how many
// cells to pass over. Two runs may not claim the same character.
std::optional<FontManifest> parseFontManifest(std::string_view text, std::string* error);

// Parses an atlas-only addition fragment, which has the same atlas map grammar but no
// name or font-wide metrics and palette.
std::optional<FontManifest> parseFontManifestFragment(std::string_view text, std::string* error);

// Where to look for the manifest describing an atlas. The character a cell carries is the
// same whatever size the art was drawn at, so one manifest serves every scale and a scaled
// atlas is described under its unscaled name.
std::string fontManifestPath(std::string_view atlasPath);

// Reads and parses the manifest for an atlas, if it has one. Returns nothing when there is
// no manifest to read, and when there is one that does not parse, having said so through
// the log.
std::optional<FontManifest> loadFontManifest(std::string_view atlasPath);

// Where an atlas the manifest names sits, at the scale the font was asked for. A font
// loaded as "gui/fonts/menu_2x.png" draws from art at 2x too, so a manifest naming
// "ascii.png" means "gui/fonts/ascii_2x.png".
std::string fontAtlasPath(std::string_view fontPath, std::string_view atlasFile);

} // namespace Ren
