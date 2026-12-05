/*
 * B M P F O N T . C P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

//  Definitions of non-inline non-template methods and global functions

#include "render/BmpFont.hpp"
#include "render/FontManifest.hpp"
#include "render/Painter.hpp"
#include "render/Pixels.hpp"
#include "render/internal/BmpFontCore.hpp"
#include "render/Surface.hpp"
#include "render/Utf8.hpp"
#include "base/Diag.hpp"
#include "base/Persistence.hpp"
#include "system/VFS.hpp"

#include "spdlog/spdlog.h"

#include <fstream>
#include <iterator>
#include <optional>
#include <utility>

PER_DEFINE_PERSISTENT(BmpFontCoreCharData);

BmpFontCore::BmpFontCore(const SysPathName& fontPath, std::size_t scale, const Ren::BmpFontMetrics& metrics)
{
    fontPath_ = fontPath;
    coreCount_ = 1;

    if (readManifest(fontPath))
    {
        readManifestAdditions(fontPath);
    }
    else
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
    //
    // A manifest that states them wins: it sits beside the art it describes, where a
    // caller passing them in is one more place for the two to drift apart.
    const Ren::BmpFontMetrics& stated
        = manifest_.has_value() && manifest_->metrics.ascender ? manifest_->metrics : metrics;

    const int lineHeight = static_cast<int>(charHeight_);
    const int scaled = static_cast<int>(scale);

    ascender_ = stated.ascender ? stated.ascender * scaled : lineHeight;
    descender_ = stated.descender * scaled;
    capHeight_ = stated.capHeight ? stated.capHeight * scaled : lineHeight;

    // Last, because a palette runs down a character and so needs to know how tall one is.
    if (manifest_.has_value() && manifest_->palette.has_value())
        applyPalette(*manifest_);
}

BmpFontCoreAtlas BmpFontCore::loadAtlas(const SysPathName& atlasPath)
{
    BmpFontCoreAtlas atlas;
    atlas.path = atlasPath;
    atlas.surface = RenSurface::createSharedSurface(atlasPath.pathname());
    atlas.surface.enableColourKeying();

    SysPathName cachePath = atlasPath;
    cachePath.extension("bin");
    if (cachePath.existsAsFile())
    {
        createFromBinaryFile(atlas, cachePath);
        // A replaced atlas may still have a width cache from the previous image.
        const auto width = static_cast<std::size_t>(atlas.surface.width());
        for (const BmpFontCoreCharData& cell : atlas.charData)
        {
            if (cell.offset_ > width || cell.width_ > width - cell.offset_)
            {
                atlas.charData.clear();
                break;
            }
        }
    }
    if (atlas.charData.empty())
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
    manifest_ = manifest;

    return true;
}

void BmpFontCore::readManifestAdditions(const SysPathName& fontPath)
{
    const std::string& path = fontPath.pathname();
    if (!path.ends_with(".json"))
        return;

    const std::size_t fontSeparator = path.find_last_of("/\\");
    const std::string fontName = fontSeparator == std::string::npos
        ? path
        : path.substr(fontSeparator + 1);
    std::string additionsPath = Ren::fontManifestPath(path);
    additionsPath.replace(additionsPath.size() - 5, 5, ".additions.json");

    for (const std::string& fragmentPath : System::getFileOverrides(additionsPath))
    {
        std::ifstream stream(fragmentPath, std::ios::binary);
        if (!stream)
        {
            spdlog::warn("Font additions {} cannot be opened", fragmentPath);
            continue;
        }

        const std::string text((std::istreambuf_iterator<char>(stream)), std::istreambuf_iterator<char>());
        std::string error;
        const std::optional<Ren::FontManifest> fragment = Ren::parseFontManifestFragment(text, &error);
        if (!fragment.has_value())
        {
            spdlog::warn("Font additions {} are not usable: {}", fragmentPath, error);
            continue;
        }

        // Every fragment atlas is named, and its scale and directory come from the font
        // being drawn and the fragment that described it, respectively. Resolving against
        // the ordinary VFS lookup here would let a later mod shadow another mod's image.
        const std::size_t separator = fragmentPath.find_last_of("/\\");
        const std::string directory = separator == std::string::npos
            ? std::string()
            : fragmentPath.substr(0, separator + 1);
        const std::string fragmentFontPath = directory + fontName;

        std::vector<BmpFontCoreAtlas> loaded;
        loaded.reserve(fragment->atlases.size());
        bool usable = true;
        for (const Ren::FontAtlas& described : fragment->atlases)
        {
            const std::string& file = described.file;
            const bool absolute = file.empty() || file.front() == '/' || file.front() == '\\'
                || (file.size() > 1 && file[1] == ':');
            bool parentTraversal = false;
            std::size_t componentStart = 0;
            while (componentStart <= file.size())
            {
                const std::size_t componentEnd = file.find_first_of("/\\", componentStart);
                const std::string_view component(file.data() + componentStart,
                    (componentEnd == std::string::npos ? file.size() : componentEnd) - componentStart);
                if (component == "..")
                    parentTraversal = true;
                if (componentEnd == std::string::npos)
                    break;
                componentStart = componentEnd + 1;
            }
            if (absolute || parentTraversal)
            {
                spdlog::warn("Font additions {} has an invalid relative atlas path '{}'; skipping it", fragmentPath, file);
                usable = false;
                break;
            }

            const SysPathName atlasPath(Ren::fontAtlasPath(fragmentFontPath, file));
            if (!atlasPath.existsAsFile())
            {
                spdlog::warn(
                    "Font additions {} names {}, which is not there",
                    fragmentPath,
                    atlasPath.pathname());
                usable = false;
                break;
            }

            if (Ren::readImage(atlasPath.pathname()).isEmpty())
            {
                spdlog::warn(
                    "Font additions {} names unreadable art {}", fragmentPath, atlasPath.pathname());
                usable = false;
                break;
            }

            BmpFontCoreAtlas atlas = loadAtlas(atlasPath);
            if (atlas.charData.size() != described.cellCount)
            {
                spdlog::warn(
                    "Font additions {} describes {} cells in {}, but the art has {}",
                    fragmentPath,
                    described.cellCount,
                    atlasPath.pathname(),
                    atlas.charData.size());
                usable = false;
                break;
            }

            loaded.push_back(std::move(atlas));
        }

        if (!usable)
            continue;

        const std::size_t firstNewAtlas = atlases_.size();
        for (BmpFontCoreAtlas& atlas : loaded)
            atlases_.push_back(std::move(atlas));

        for (const auto& [codepoint, location] : fragment->glyphs)
        {
            glyphs_[codepoint] = Ren::GlyphLocation{
                .atlas = firstNewAtlas + location.atlas,
                .cell = location.cell,
            };
        }
    }
}

namespace
{

// How far down a character a row is, as the fraction the palette is read at.
//
// Divided by the number of rows, not by one less, so the bottom row stops short of the end
// of the run. That is the convention the art was generated under -- machines-font-resizer
// uses i/destHeight -- and its gradient end was tuned against it, one step further than the
// colour actually wanted. Dividing by rows - 1 here would push every row's ink down the run
// and undo that tuning.
//
// It also makes the scales line up: at twice the size there are twice the rows, so row 2i
// falls exactly where row i does and one palette serves both.
double runDown(std::size_t row, std::size_t rows)
{
    return rows > 0 ? static_cast<double>(row) / static_cast<double>(rows) : 0.0;
}

} // namespace

void BmpFontCore::applyPalette(const Ren::FontManifest& manifest)
{
    // The mask says which ink level a pixel is, not what colour: white is the body of a
    // character and grey its accent, so one set of shapes serves a family of fonts.
    constexpr unsigned char c_AccentLevel = 128;

    for (std::size_t index = 0; index != atlases_.size(); ++index)
    {
        // Which characters this atlas holds decides whether it is generated at all.
        bool anyText = false;
        std::vector<char32_t> mine;
        for (const std::pair<const char32_t, Ren::GlyphLocation>& glyph : glyphs_)
        {
            if (glyph.second.atlas != index)
                continue;

            mine.push_back(glyph.first);
            anyText = anyText || !Ren::Unicode::isPrivateUse(glyph.first);
        }

        if (mine.empty() || (!anyText && !manifest.colourIcons))
            continue;

        BmpFontCoreAtlas& atlas = atlases_[index];

        // Read the file rather than the surface. A surface's own readback goes through the
        // device and only answers inside a frame, and fonts are built long before there is
        // one -- asking it here aborts on a precondition.
        Ren::Pixels pixels = Ren::readImage(atlas.path.pathname());
        if (pixels.isEmpty())
        {
            spdlog::warn(
                "Font {} cannot read {} back to colour it", manifest.name, atlas.path.pathname());
            continue;
        }

        const std::size_t glyphRows = static_cast<std::size_t>(pixels.height - 1);

        for (const char32_t codepoint : mine)
        {
            const std::unordered_map<char32_t, Ren::FontPalette>::const_iterator override
                = manifest.paletteOverrides.find(codepoint);
            const Ren::FontPalette& palette
                = override != manifest.paletteOverrides.end() ? override->second : *manifest.palette;

            const BmpFontCoreCharData& cell = atlas.charData[glyphs_.at(codepoint).cell];
            for (std::size_t x = cell.offset_; x != cell.offset_ + cell.width_; ++x)
            {
                for (std::size_t y = 0; y != glyphRows; ++y)
                {
                    unsigned char* const pixel
                        = pixels.rgba.data() + 4 * (y * static_cast<std::size_t>(pixels.width) + x);
                    if (pixel[3] == 0)
                        continue;

                    const bool isAccent = palette.accent.has_value() && pixel[0] == c_AccentLevel;
                    const Ren::FontInk ink
                        = isAccent ? *palette.accent : palette.at(runDown(y, charHeight_));

                    pixel[0] = ink.red;
                    pixel[1] = ink.green;
                    pixel[2] = ink.blue;
                }
            }
        }

        RenSurface coloured = RenSurface::createAnonymousSurface(Ren::Size(pixels.width, pixels.height));
        coloured.copyFromRGBABuffer(reinterpret_cast<const uint*>(pixels.rgba.data()));
        coloured.enableColourKeying();
        atlas.surface = coloured;
    }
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
