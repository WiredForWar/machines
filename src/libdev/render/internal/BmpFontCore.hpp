#pragma once

#include "render/BmpFont.hpp"
#include "render/Surface.hpp"
#include "system/PathName.hpp"
#include "ctl/Vector.hpp"

#include "render/FontManifest.hpp"

#include <cstddef>
#include <optional>
#include <unordered_map>
#include <vector>

struct BmpFontCoreCharData
{
    size_t offset_;
    size_t width_;
    PER_MEMBER_PERSISTENT_DEFAULT(BmpFontCoreCharData);
};

PER_READ_WRITE(BmpFontCoreCharData);
PER_DECLARE_PERSISTENT(BmpFontCoreCharData);

// One image of a font's art, and where along it each of its cells sits.
struct BmpFontCoreAtlas
{
    RenSurface surface;
    ctl_vector<BmpFontCoreCharData> charData;

    // Where the art came from, for reading it back without a rendering device.
    SysPathName path;
};

struct BmpFontCore
{
    BmpFontCore(const SysPathName& fontPath, std::size_t scale, const Ren::BmpFontMetrics& metrics);

    // Reads an image and cuts it into cells, using the cached widths beside it if there are
    // any and writing them if there are not.
    BmpFontCoreAtlas loadAtlas(const SysPathName& atlasPath);

    static void calculateProportionalFontWidthData(BmpFontCoreAtlas& atlas, const SysPathName& cachePath);
    static void createFromBinaryFile(BmpFontCoreAtlas& atlas, const SysPathName& cachePath);

    // Loads the atlases a manifest names and maps its characters onto them. Answers whether
    // the manifest could be used; a font falls back to its own single image if not.
    bool readManifest(const SysPathName& fontPath);

    // Adds atlas-only glyph fragments for the named menu font, skipping a fragment that
    // is malformed or does not fit its art.
    void readManifestAdditions(const SysPathName& fontPath);

    // Puts the font's colour onto art drawn as a shape. An atlas holding nothing but
    // Private Use characters is left as it was drawn: those are the icons, which carry
    // their own colours and are never generated.
    void applyPalette(const Ren::FontManifest& manifest);

    static bool endOfChar(const RenSurface& surface, int x);

    std::vector<BmpFontCoreAtlas> atlases_;

    // Kept from the load so that the palette can be put on once the glyph height is known,
    // a palette running down a character.
    std::optional<Ren::FontManifest> manifest_;

    // Where each character is. Empty for a font with no manifest beside it, whose cells
    // nothing has put a name to.
    std::unordered_map<char32_t, Ren::GlyphLocation> glyphs_;

    SysPathName fontPath_;
    size_t coreCount_{};
    size_t maxCharWidth_{};
    size_t charHeight_{};
    int ascender_{};
    int descender_{};
    int capHeight_{};
};
