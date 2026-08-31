/*
 * M E N U T E X T . C P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

//  Definitions of non-inline non-template methods and global functions

#include "MenuText.hpp"

#include "gui/Font.hpp"
#include "gui/gui.hpp"
#include "gui/GuiPainter.hpp"
#include "machgui/gui.hpp"
#include "machgui/ui/MenuStyle.hpp"
#include "render/Font.hpp"
#include "render/TextOptions.hpp"
#include "render/Utf8.hpp"

#include <optional>
#include <string_view>

#include <cstring>
#include <limits>

namespace
{

// Removes the last character of a line and hands it back, so that a word carried onto the
// next line keeps its multi-byte characters whole.
std::string takeLastCharacter(std::string& line)
{
    std::size_t begins = line.size();
    Ren::Unicode::previousCodepoint(line, begins);

    std::string taken = line.substr(begins);
    line.erase(begins);

    return taken;
}

template <class Metrics>
std::vector<std::string> chopUpTextImpl(const std::string& text, std::size_t maxWidth, const Metrics& metrics)
{
    // WARNING : this function breaks down if the width is not big enough to store at least 6 characters.

    std::vector<std::string> result;

    std::string choppedUpText;
    std::size_t charPos = 0;
    std::size_t curWidth = 0;
    bool beginningOfLine = true;

    while (charPos < text.length())
    {
        // A character rather than a byte, so that a line is never broken in the middle of
        // one and a glyph two bytes wide is measured once.
        std::size_t afterChar = charPos;
        const char32_t curChar = Ren::Unicode::nextCodepoint(text, afterChar);
        const std::string_view curBytes
            = std::string_view(text).substr(charPos, afterChar - charPos);

        // Ignore spaces at beginning of line
        if (beginningOfLine && curChar == U' ')
        {
        }
        else if (curChar == U'\r')
        {
            beginningOfLine = true;
            result.push_back(choppedUpText);
            choppedUpText = "";
            curWidth = 0;

            if (afterChar < text.length() && text[afterChar] == '\n')
            {
                ++afterChar;
            }
        }
        // Force new line
        else if (curChar == U'\n')
        {
            // Reset beginningOfLine flag
            beginningOfLine = true;
            result.push_back(choppedUpText);
            choppedUpText = "";
            curWidth = 0;
        }
        // Is text gonna be too wide if we add this character?
        else if (metrics.widthAfterAppend(choppedUpText, curWidth, curBytes) > maxWidth)
        {
            // Get pointer to character ten position from end of string.
            const char* almostStrEnd = choppedUpText.c_str();
            if (choppedUpText.length() > 11)
                almostStrEnd = &choppedUpText.c_str()[choppedUpText.length() - 11];

            // Add part of text to pStrings...

            // Do we have a nice break, i.e. a space character, therefore not having to
            // chop a word in two...
            if (curChar == U' ')
            {
                result.push_back(choppedUpText);
                choppedUpText = "";
                curWidth = 0;

                // Reset beginningOfLine flag
                beginningOfLine = true;
            }
            // Does space exist in last ten characters? If it does it's worth moving the
            // beginning of the word onto the next line...
            else if (std::strchr(almostStrEnd, ' '))
            {
                // Remove beginning of last word from this line and stuff on next line...
                std::string newLine;
                // Remove last chars until we find a space
                while (!choppedUpText.empty() && choppedUpText.back() != ' ')
                {
                    newLine.insert(0, takeLastCharacter(choppedUpText));
                }
                newLine += curBytes;
                result.push_back(choppedUpText);
                choppedUpText = newLine;
                curWidth = metrics.width(choppedUpText);

                // We are putting stuff onto the next line therefore the beginningOfLine flag should not be reset.
                beginningOfLine = false;
            }
            else
            {
                // Splitting word across two lines...
                std::string newLine;

                // Remove as many characters as necessary so that a hyphen can be
                // added at the end of the line.
                while (!choppedUpText.empty())
                {
                    const std::size_t width = metrics.width(choppedUpText);
                    if (metrics.widthAfterAppend(choppedUpText, width, "-") <= maxWidth)
                    {
                        break;
                    }

                    newLine.insert(0, takeLastCharacter(choppedUpText));
                }

                choppedUpText += '-';
                result.push_back(choppedUpText);
                // Start of next line
                choppedUpText = newLine;
                choppedUpText += curBytes;
                curWidth = metrics.width(choppedUpText);

                // We are putting stuff onto the next line therefore the beginningOfLine flag should not be reset.
                beginningOfLine = false;
            }
        }
        else
        {
            // We CAN add this character without overflowing maxWidth...
            choppedUpText += curBytes;
            curWidth = metrics.width(choppedUpText);

            beginningOfLine = false;
        }

        charPos = afterChar;
    }

    if (choppedUpText.length() != 0)
    {
        result.push_back(choppedUpText);
    }

    return result;
}

struct BmpFontMetrics
{
    const GuiBmpFont* pFont{};

    // A space is as wide as the font was told to make it, not as wide as whatever the
    // atlas happens to hold at that cell.
    std::size_t codepointWidth(char32_t codepoint) const
    {
        if (codepoint == U' ')
            return static_cast<std::size_t>(pFont->spaceCharWidth());

        const std::optional<Ren::BmpFontGlyph> art = pFont->glyph(codepoint);

        return art ? art->width : 0;
    }

    std::size_t charWidth(std::string_view character) const
    {
        std::size_t pos = 0;

        return codepointWidth(Ren::Unicode::nextCodepoint(character, pos));
    }

    std::size_t spacing() const { return static_cast<std::size_t>(pFont->spacing()); }

    std::size_t width(const std::string& text) const
    {
        const std::size_t s = spacing();
        std::size_t w = 0;
        std::size_t pos = 0;
        while (pos < text.size())
        {
            const std::size_t begins = pos;
            w += codepointWidth(Ren::Unicode::nextCodepoint(text, pos)) + (begins == 0 ? 0 : s);
        }
        return w;
    }

    std::size_t widthAfterAppend(
        const std::string& line,
        std::size_t currentWidth,
        std::string_view character) const
    {
        return currentWidth + charWidth(character) + (line.empty() ? 0 : spacing());
    }
};

struct TtfFontMetrics
{
    const Ren::Font* pFont{};
    const Ren::TextOptions* pOptions{};

    std::size_t width(const std::string& text) const
    {
        return static_cast<std::size_t>(pFont->horizontalAdvance(text, *pOptions));
    }

    std::size_t widthAfterAppend(
        const std::string& line,
        std::size_t,
        std::string_view character) const
    {
        std::string tmp = line;
        tmp += character;
        return static_cast<std::size_t>(pFont->horizontalAdvance(tmp, *pOptions));
    }
};
}

strings MachGuiMenuText::chopUpText(const std::string& text, size_t maxWidth, const GuiBmpFont& font)
{
    const BmpFontMetrics metrics { &font };
    return chopUpTextImpl(text, maxWidth, metrics);
}

strings MachGuiMenuText::chopUpText(
    const std::string& text, size_t maxWidth, const Ren::Font& font, const Ren::TextOptions& options)
{
    const TtfFontMetrics metrics { &font, &options };
    return chopUpTextImpl(text, maxWidth, metrics);
}

MachGuiMenuText::MachGuiMenuText(
    GuiDisplayable* pParent,
    const ResolvedUiString& str,
    const SysPathName& bitmapFontPath,
    Gui::Alignment alignment)
    : GuiDisplayable(pParent)
    , bitmapFontPath_(bitmapFontPath)
    , alignment_(alignment)
{
    breakIntoLines(str, std::numeric_limits<std::size_t>::max());

    TEST_INVARIANT;
}

MachGuiMenuText::MachGuiMenuText(
    GuiDisplayable* pParent,
    const Gui::Box& box,
    const ResolvedUiString& str,
    const SysPathName& bitmapFontPath,
    Gui::Alignment alignment)
    : GuiDisplayable(pParent, box)
    , bitmapFontPath_(bitmapFontPath)
    , alignment_(alignment)
{
    breakIntoLines(str, width());

    TEST_INVARIANT;
}

MachGuiMenuText::MachGuiMenuText(
    GuiDisplayable* pParent,
    const ResolvedUiString& str,
    const Ren::Font& font,
    const Ren::TextOptions& options,
    Gui::Alignment alignment)
    : GuiDisplayable(pParent)
    , font_(&font)
    , textOptions_(options)
    , alignment_(alignment)
{
    breakIntoLines(str, std::numeric_limits<std::size_t>::max());

    TEST_INVARIANT;
}

MachGuiMenuText::MachGuiMenuText(
    GuiDisplayable* pParent,
    const Gui::Box& box,
    const ResolvedUiString& str,
    const Ren::Font& font,
    const Ren::TextOptions& options,
    Gui::Alignment alignment)
    : GuiDisplayable(pParent, box)
    , font_(&font)
    , textOptions_(options)
    , alignment_(alignment)
{
    breakIntoLines(str, width());

    TEST_INVARIANT;
}

void MachGuiMenuText::breakIntoLines(const ResolvedUiString& str, std::size_t maxWidth)
{
    if (font_)
    {
        fontHeight_ = font_->height();
        strings_ = chopUpText(str, maxWidth, *font_, textOptions_);
    }
    else
    {
        const GuiBmpFont& font = Gui::getFont(bitmapFontPath_);
        fontHeight_ = font.height();
        strings_ = chopUpText(str, maxWidth, font);
    }
}

MachGuiMenuText::~MachGuiMenuText()
{
    TEST_INVARIANT;
}

void MachGuiMenuText::CLASS_INVARIANT
{
    INVARIANT(this != nullptr);
}

std::ostream& operator<<(std::ostream& o, const MachGuiMenuText& t)
{

    o << "MachGuiMenuText " << static_cast<const void*>(&t) << " start" << std::endl;
    o << "MachGuiMenuText " << static_cast<const void*>(&t) << " end" << std::endl;

    return o;
}

std::size_t MachGuiMenuText::lineWidth(const std::string& line) const
{
    if (font_)
        return static_cast<std::size_t>(font_->horizontalAdvance(line, textOptions_));

    return static_cast<std::size_t>(Gui::getFont(bitmapFontPath_).horizontalAdvance(line));
}

std::size_t MachGuiMenuText::textHeight() const
{
    if (strings_.empty())
        return 0;

    const std::size_t lineSpacing = 1 * MachGui::menuScaleFactor();
    return (strings_.size() * (fontHeight_ + lineSpacing)) - lineSpacing;
}

Gui::Size MachGuiMenuText::sizeHint() const
{
    std::size_t widest = 0;
    for (const std::string& line : strings_)
        widest = std::max(widest, lineWidth(line));

    return Gui::Size(widest, textHeight());
}

int MachGuiMenuText::baselineAt(MATHEX_SCALAR height) const
{
    if (strings_.empty())
        return -1;

    // The first line is the one that lines up with the rest of the row; the ones
    // under it follow from it.
    const MATHEX_SCALAR forOneLine = height - (static_cast<MATHEX_SCALAR>(textHeight()) - fontHeight_);

    if (font_)
        return Gui::baselineIn(forOneLine, *font_);

    return Gui::baselineIn(forOneLine, Gui::getFont(bitmapFontPath_));
}

// virtual
void MachGuiMenuText::doDisplay()
{
    const std::size_t totalHeight = textHeight();

    ASSERT_INFO(totalHeight);
    ASSERT_INFO(height());
    // ASSERT(totalHeight <= height(), "height required to render text is greater than the height assigned");

    // Where the first line starts. Centring puts the capitals in the middle of the
    // box rather than the line box around them, so that the text sits on the same
    // line as anything drawn beside it in the same height of box.
    auto startYFor = [&](int ascender, int capHeight) -> int {
        const int boxTop = absoluteBoundary().minCorner().y();

        Gui::Alignment verticalAlignment = alignment_ & Gui::AlignVertical_Mask;
        if (!verticalAlignment) {
            // Vertical center is the default behavior
            verticalAlignment = Gui::AlignVCenter;
        }

        if (verticalAlignment & Gui::AlignTop)
            return boxTop;

        if (verticalAlignment & Gui::AlignBottom)
            return boxTop + height() - totalHeight;

        // Every line past the first takes room off the box the first is centred in,
        // which centres the block of them without centring each one.
        const MATHEX_SCALAR forOneLine = height() - (totalHeight - fontHeight_);

        return boxTop + Gui::baselineIn(forOneLine, capHeight) - ascender;
    };

    auto drawText = [&](int startY, auto textWidthCb, auto drawTextCb) {
        for (std::size_t i = 0; i < strings_.size(); ++i)
        {
            int textWidth = textWidthCb(strings_[i]);
            int textX = 0;

            if (alignment_ & Gui::AlignHCenter)
                textX = absoluteBoundary().minCorner().x() + ((width() - textWidth) / 2.0);
            else if (alignment_ & Gui::AlignRight)
                textX = absoluteBoundary().minCorner().x() + width() - textWidth;
            else if (alignment_ & Gui::AlignLeft)
                textX = absoluteBoundary().minCorner().x();

            int textY = startY + (i * (fontHeight_ + 1 * MachGui::menuScaleFactor()));

            drawTextCb(Gui::Coord(textX, textY), strings_[i]);
        }
    };

    if (font_)
    {
        const Ren::Font& font = *font_;
        auto textWidthCb = [&](const std::string& text) -> int { return font.horizontalAdvance(text, textOptions_); };
        auto drawTextCb = [&](const Gui::Coord& coord, const std::string& text)
        {
            GuiPainter& p = GuiPainter::instance();
            p.drawText(coord, text, textOptions_, font);
        };

        drawText(startYFor(font.ascender(), font.capHeight()), textWidthCb, drawTextCb);
    }
    else
    {
        const GuiBmpFont font(Gui::getFont(bitmapFontPath_));

        auto textWidthCb = [&font](const std::string& text) -> int { return font.horizontalAdvance(text); };
        auto drawTextCb
            = [&font](const Gui::Coord& coord, const std::string& text) { GuiPainter::instance().drawText(text, Ren::Point(coord.x(), coord.y()), font, 1000); };

        drawText(startYFor(font.ascender(), font.capHeight()), textWidthCb, drawTextCb);
    }
    // GuiPainter::instance().hollowRectangle(absoluteBoundary(), Gui::RED(), 1);
}
