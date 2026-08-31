#pragma once

#include "render/BmpFont.hpp"
#include "render/Surface.hpp"
#include "system/PathName.hpp"
#include "ctl/Vector.hpp"

#include <cstddef>
#include <unordered_map>

struct BmpFontCoreCharData
{
    size_t offset_;
    size_t width_;
    PER_MEMBER_PERSISTENT_DEFAULT(BmpFontCoreCharData);
};

PER_READ_WRITE(BmpFontCoreCharData);
PER_DECLARE_PERSISTENT(BmpFontCoreCharData);

struct BmpFontCore
{
    BmpFontCore(const SysPathName& fontPath, std::size_t scale, const Ren::BmpFontMetrics& metrics);

    void calculateProportionalFontWidthData(const SysPathName& persistFontPath);
    void createFromBinaryFile(const SysPathName& persistFontPath);
    void readManifest(const SysPathName& fontPath);

    bool endOfChar(int);

    RenSurface fontBmp_;
    ctl_vector<BmpFontCoreCharData> charData_;

    // Which cell of charData_ holds a character. Empty for an atlas with no manifest
    // beside it, whose cells nothing has put a name to.
    std::unordered_map<char32_t, std::size_t> glyphCells_;

    SysPathName fontPath_;
    size_t coreCount_{};
    size_t maxCharWidth_{};
    size_t charHeight_{};
    int ascender_{};
    int descender_{};
    int capHeight_{};
};
