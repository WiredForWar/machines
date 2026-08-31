#pragma once

#include "render/BmpFont.hpp"
#include "render/Surface.hpp"
#include "system/PathName.hpp"
#include "ctl/Vector.hpp"

#include "render/FontManifest.hpp"

#include <cstddef>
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

    static bool endOfChar(const RenSurface& surface, int x);

    std::vector<BmpFontCoreAtlas> atlases_;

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
