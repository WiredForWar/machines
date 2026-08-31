/*
 * B M P F O N T . H P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

/*
    Ren::BmpFont

    Support for bitmap fonts. Characters can be different widths so you can set the font as
    proportional or fixed spacing. At present, this font only draws text in a single line, it
    will ignore carridge return etc.
*/

#pragma once

#include "base/base.hpp"
#include "render/Alignment.hpp"
#include "render/Colour.hpp"
#include "render/render.hpp"
#include "system/PathName.hpp"

#include <optional>
#include <string_view>

#include <cstddef>

class RenSurface;

struct BmpFontCore;

namespace Ren {

class Painter;

// What a line of a bitmap font is made of, in the measurements of the unscaled art.
// The ascender is the rise above the baseline and the descender the drop below it,
// negative, so that the height is the two apart. The cap height is how far a capital
// letter reaches above the baseline.
struct BmpFontMetrics
{
    int ascender{};
    int descender{};
    int capHeight{};
};

// One character's art: the image holding it, and where along that image it sits.
//
// A font's art may be cut across several images -- letters in one, icons in another -- so
// where a character is drawn from is part of the answer, not something a caller can assume.
struct BmpFontGlyph
{
    const RenSurface* atlas{};
    std::size_t offset{};
    std::size_t width{};
};

class BmpFont
// Canonical form revoked
{
public:
    enum FontType
    {
        PROPORTIONAL,
        FIXED_SPACE
    };

    BmpFont(); // Default constructor to satisfy std::vector. DO NOT USE!!!

    // The scale the atlas was produced at, which says how many lines at the bottom of
    // it are the undisplayable end-of-character markers rather than glyph. An atlas is
    // drawn by hand and scaled by hand, so its metrics are given by hand too; given
    // none, a line is taken to be all ascender and all capital.
    explicit BmpFont(const SysPathName& fontPath, std::size_t scale = 1, const BmpFontMetrics& metrics = {});
    BmpFont(const BmpFont&);
    BmpFont& operator=(const BmpFont&);
    ~BmpFont();

    size_t height() const;
    int ascender() const;
    int descender() const;
    int capHeight() const;

    // Where a character's art sits in the atlas, or nothing if the font does not have that
    // character.
    //
    // A font with a manifest beside its atlas knows which cell carries which character. One
    // without is indexed by the character's own number, which is what the art was cut under
    // and is right for the ASCII every atlas begins with.
    std::optional<BmpFontGlyph> glyph(char32_t codepoint) const;

    // The maximum width of a character in the font. The spacing that will be used by
    // Fixed space fonts
    size_t maxCharWidth() const;

    const RenColour& underlineColour() const;

    // Get/Set font type ( proportional or fixed space ).
    FontType fontType() const;
    void fontType(FontType);

    // Set/Get width of space character. Note that the "spacing" is still used after a space char is displayed.
    size_t spaceCharWidth() const;
    void spaceCharWidth(size_t);

    // Set/Get spacing between characters
    size_t spacing() const;
    void spacing(size_t);

    // Switch underline on/off
    void underline(bool);
    bool underline() const;
    void underlineColour(RenColour colour);

    // Return the display width of "text" without actually rendering the text.
    int horizontalAdvance(const std::string_view& text) const;

    const SysPathName& fontPath() const;

private:
    void CLASS_INVARIANT;

    friend class Painter;
    friend std::ostream& operator<<(std::ostream& o, const BmpFont& t);

    BmpFontCore* pFontCore_ = nullptr;
    FontType fontType_ = PROPORTIONAL;
    size_t spaceCharWidth_{};
    size_t spacing_{};
    bool underline_ = false;
    RenColour underlineColour_{};
};

} // namespace Ren
