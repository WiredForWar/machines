/*
 * B M P F O N T . C P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

//  Definitions of non-inline non-template methods and global functions

#include "render/BmpFont.hpp"
#include "render/FontManifest.hpp"
#include "render/Painter.hpp"
#include "render/internal/BmpFontCore.hpp"
#include "render/Surface.hpp"
#include "render/Utf8.hpp"
#include "base/Diag.hpp"
#include "base/Persistence.hpp"
#include "system/VFS.hpp"

#include "spdlog/spdlog.h"

#include <optional>
#include <utility>

PER_DEFINE_PERSISTENT(BmpFontCoreCharData);

BmpFontCore::BmpFontCore(const SysPathName& fontPath, std::size_t scale, const Ren::BmpFontMetrics& metrics)
{
    fontPath_ = fontPath;
    coreCount_ = 1;

    if (!readManifest(fontPath))
    {
        // No manifest, or one that does not fit: the font is the single image it was asked
        // for, indexed by the character's own number.
        atlases_.push_back(loadAtlas(fontPath));
    }

    for (const BmpFontCoreAtlas& atlas : atlases_)
    {
        for (const BmpFontCoreCharData& cell : atlas.charData)
            maxCharWidth_ = std::max(maxCharWidth_, cell.width_);
    }

    // Preserve the scaled line height for layout. Some upscaled glyphs extend
    // below it into the rows above the atlas's final marker row.
    charHeight_ = atlases_.front().surface.height() - scale;

    // The art is scaled whole, so the metrics of the art scale with it. An atlas
    // nobody has written the metrics down for is taken to be all ascender and all
    // capital, which places its text where it was placed before there were any.
    const int lineHeight = static_cast<int>(charHeight_);
    const int scaled = static_cast<int>(scale);

    ascender_ = metrics.ascender ? metrics.ascender * scaled : lineHeight;
    descender_ = metrics.descender * scaled;
    capHeight_ = metrics.capHeight ? metrics.capHeight * scaled : lineHeight;
}

BmpFontCoreAtlas BmpFontCore::loadAtlas(const SysPathName& atlasPath)
{
    BmpFontCoreAtlas atlas;
    atlas.surface = RenSurface::createSharedSurface(atlasPath.pathname());
    atlas.surface.enableColourKeying();

    SysPathName cachePath = atlasPath;
    cachePath.extension("bin");
    if (cachePath.existsAsFile())
        createFromBinaryFile(atlas, cachePath);
    else
        calculateProportionalFontWidthData(atlas, cachePath);

    return atlas;
}

bool BmpFontCore::readManifest(const SysPathName& fontPath)
{
    const std::optional<Ren::FontManifest> manifest = Ren::loadFontManifest(fontPath.pathname());
    if (!manifest.has_value())
        return false;

    std::vector<BmpFontCoreAtlas> loaded;
    for (const Ren::FontAtlas& described : manifest->atlases)
    {
        const SysPathName path = described.file.empty()
            ? fontPath
            : SysPathName(System::findFile(Ren::fontAtlasPath(fontPath.pathname(), described.file)));

        if (!described.file.empty() && !path.existsAsFile())
        {
            spdlog::warn(
                "Font manifest for {} names {}, which is not there",
                fontPath.pathname(),
                path.pathname());
            return false;
        }

        BmpFontCoreAtlas atlas = loadAtlas(path);

        // Cells are ordinal, so an atlas whose marker line separates a different number of
        // them than the manifest accounts for is different art, and every character past
        // the first disagreement would come out as its neighbour.
        if (atlas.charData.size() != described.cellCount)
        {
            spdlog::warn(
                "Font manifest for {} describes {} cells in {}, but the art has {}",
                fontPath.pathname(),
                described.cellCount,
                path.pathname(),
                atlas.charData.size());
            return false;
        }

        loaded.push_back(std::move(atlas));
    }

    if (loaded.empty())
        return false;

    atlases_ = std::move(loaded);
    glyphs_ = manifest->glyphs;

    return true;
}

void BmpFontCore::createFromBinaryFile(BmpFontCoreAtlas& atlas, const SysPathName& cachePath)
{
    DEBUG_STREAM(DIAG_NEIL, "BmpFontCore::createFromBinaryFile " << cachePath << std::endl);
    std::ifstream str(cachePath.c_str(), std::ios::binary);
    PerIstream istr(str);

    size_t ignoredMaxCharWidth = 0;
    istr >> atlas.charData;
    istr >> ignoredMaxCharWidth;
}

void BmpFontCore::calculateProportionalFontWidthData(BmpFontCoreAtlas& atlas, const SysPathName& cachePath)
{
    int bmpXPos = 0;
    size_t widest = 0;

    while (bmpXPos < atlas.surface.width())
    {
        int startXPos = bmpXPos;

        while (bmpXPos < atlas.surface.width() && !endOfChar(atlas.surface, bmpXPos))
        {
            ++bmpXPos;
        }

        BmpFontCoreCharData newCharData;
        newCharData.width_ = bmpXPos - startXPos;
        widest = std::max(widest, newCharData.width_);
        newCharData.offset_ = startXPos;
        atlas.charData.push_back(newCharData);

        ++bmpXPos;
    }

    std::ofstream str(cachePath.c_str(), std::ios::binary);
    PerOstream ostr(str);

    ostr << atlas.charData;
    ostr << widest;

    DEBUG_STREAM(
        DIAG_NEIL,
        "BmpFontCore::calculateProportionalFontWidthData ( num chars : " << atlas.charData.size() << " )"
                                                                         << std::endl);
}

bool BmpFontCore::endOfChar(const RenSurface& surface, int x)
{
    RenColour colour;
    static const RenColour white = RenColour::white();

    surface.getPixel(x, surface.height() - 1, &colour);

    return colour.operator==(white);
}

namespace Ren
{

const SysPathName& BmpFont::fontPath() const
{
    return pFontCore_->fontPath_;
}

BmpFont::BmpFont()
{
}

BmpFont::BmpFont(const SysPathName& fontPath, std::size_t scale, const BmpFontMetrics& metrics)
{
    pFontCore_ = new BmpFontCore(fontPath, scale, metrics);

    TEST_INVARIANT;
}

BmpFont::~BmpFont()
{
    TEST_INVARIANT;

    if (!pFontCore_)
        return;

    --pFontCore_->coreCount_;
    if (pFontCore_->coreCount_ == 0)
    {
        delete pFontCore_;
    }
}

BmpFont::BmpFont(const BmpFont& copy)
{
    pFontCore_ = copy.pFontCore_;
    fontType_ = copy.fontType_;
    spaceCharWidth_ = copy.spaceCharWidth_;
    spacing_ = copy.spacing_;
    underlineColour_ = copy.underlineColour_;
    underline_ = copy.underline_;

    if (pFontCore_)
    {
        ++pFontCore_->coreCount_;
    }
}

BmpFont& BmpFont::operator=(const BmpFont& rhs)
{
    if (this != &rhs)
    {
        pFontCore_ = rhs.pFontCore_;
        fontType_ = rhs.fontType_;
        spaceCharWidth_ = rhs.spaceCharWidth_;
        spacing_ = rhs.spacing_;
        underlineColour_ = rhs.underlineColour_;
        underline_ = rhs.underline_;

        if (pFontCore_)
        {
            ++pFontCore_->coreCount_;
        }
    }

    return *this;
}

void BmpFont::CLASS_INVARIANT
{
    INVARIANT(this != nullptr);
}

std::ostream& operator<<(std::ostream& o, const BmpFont& t)
{

    o << "BmpFont " << static_cast<const void*>(&t) << " start" << std::endl;
    o << "BmpFont " << static_cast<const void*>(&t) << " end" << std::endl;

    return o;
}

size_t BmpFont::height() const
{
    return pFontCore_->charHeight_;
}

int BmpFont::ascender() const
{
    return pFontCore_->ascender_;
}

int BmpFont::descender() const
{
    return pFontCore_->descender_;
}

int BmpFont::capHeight() const
{
    return pFontCore_->capHeight_;
}

std::optional<BmpFontGlyph> BmpFont::glyph(char32_t codepoint) const
{
    Ren::GlyphLocation where{};

    if (pFontCore_->glyphs_.empty())
    {
        // Nobody has said what this art holds, so the only reading left is the one it was
        // cut under: one image, and the cell is the character's own number.
        where.cell = static_cast<std::size_t>(codepoint);
    }
    else
    {
        const std::unordered_map<char32_t, Ren::GlyphLocation>::const_iterator it
            = pFontCore_->glyphs_.find(codepoint);
        if (it == pFontCore_->glyphs_.end())
            return {};

        where = it->second;
    }

    if (where.atlas >= pFontCore_->atlases_.size())
        return {};

    const BmpFontCoreAtlas& atlas = pFontCore_->atlases_[where.atlas];
    if (where.cell >= atlas.charData.size())
        return {};

    const BmpFontCoreCharData& cell = atlas.charData[where.cell];

    return BmpFontGlyph{
        .atlas = &atlas.surface,
        .offset = cell.offset_,
        .width = cell.width_,
    };
}

size_t BmpFont::maxCharWidth() const
{
    return pFontCore_->maxCharWidth_;
}

const RenColour& BmpFont::underlineColour() const
{
    return underlineColour_;
}

BmpFont::FontType BmpFont::fontType() const
{
    return fontType_;
}

void BmpFont::fontType(BmpFont::FontType fontType)
{
    fontType_ = fontType;
}

size_t BmpFont::spaceCharWidth() const
{
    return spaceCharWidth_;
}

void BmpFont::spaceCharWidth(size_t spaceCharWidth)
{
    spaceCharWidth_ = spaceCharWidth;
}

size_t BmpFont::spacing() const
{
    return spacing_;
}

void BmpFont::spacing(size_t spacing)
{
    spacing_ = spacing;
}

void BmpFont::underline(bool underl)
{
    underline_ = underl;
}

bool BmpFont::underline() const
{
    return underline_;
}

void BmpFont::underlineColour(RenColour colour)
{
    underlineColour_ = colour;
}

int BmpFont::horizontalAdvance(const std::string_view& text) const
{
    int xPos = 0;

    std::size_t pos{0};
    while (pos < text.size())
    {
        const char32_t codepoint = Unicode::nextCodepoint(text, pos);

        if (codepoint == U' ') // Special handling for space character
        {
            xPos += spaceCharWidth_ + spacing_;
        }
        // A cell of no width is one the marker line left empty, which is not a character
        // the font can draw however the manifest reads.
        else if (const std::optional<BmpFontGlyph> art = glyph(codepoint); art && art->width)
        {
            // Add character width and spacing width
            if (fontType_ == PROPORTIONAL)
                xPos += art->width + spacing_;
            else
                xPos += maxCharWidth() + spacing_;
        }
    }

    return xPos;
}

} // namespace Ren

void perWrite(PerOstream& ostr, const BmpFontCoreCharData& data)
{
    ostr << data.offset_;
    ostr << data.width_;
}

void perRead(PerIstream& istr, BmpFontCoreCharData& data)
{
    istr >> data.offset_;
    istr >> data.width_;
}

/* End BMPFONT.CPP *****************************************************/
