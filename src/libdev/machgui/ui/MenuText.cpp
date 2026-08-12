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

#include <cstring>
#include <limits>

namespace
{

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
        const char curChar = text[charPos];

        // Ignore spaces at beginning of line
        if (beginningOfLine && curChar == ' ')
        {
        }
        else if (curChar == '\r')
        {
            beginningOfLine = true;
            result.push_back(choppedUpText);
            choppedUpText = "";
            curWidth = 0;

            if (charPos + 1 < text.length() && text[charPos + 1] == '\n')
            {
                ++charPos;
            }
        }
        // Force new line
        else if (curChar == '\n')
        {
            // Reset beginningOfLine flag
            beginningOfLine = true;
            result.push_back(choppedUpText);
            choppedUpText = "";
            curWidth = 0;
        }
        // Is text gonna be too wide if we add this character?
        else if (metrics.widthAfterAppend(choppedUpText, curWidth, curChar) > maxWidth)
        {
            // Get pointer to character ten position from end of string.
            const char* almostStrEnd = choppedUpText.c_str();
            if (choppedUpText.length() > 11)
                almostStrEnd = &choppedUpText.c_str()[choppedUpText.length() - 11];

            // Add part of text to pStrings...

            // Do we have a nice break, i.e. a space character, therefore not having to
            // chop a word in two...
            if (curChar == ' ')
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
                while (choppedUpText[choppedUpText.length() - 1] != ' ')
                {
                    const char lastChar = choppedUpText[choppedUpText.length() - 1];
                    newLine = lastChar + newLine;
                    choppedUpText.erase(choppedUpText.length() - 1, 1);
                }
                newLine += curChar;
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
                    if (metrics.widthAfterAppend(choppedUpText, width, '-') <= maxWidth)
                    {
                        break;
                    }

                    const char lastChar = choppedUpText[choppedUpText.length() - 1];
                    newLine = lastChar + newLine;
                    choppedUpText.erase(choppedUpText.length() - 1, 1);
                }

                choppedUpText += '-';
                result.push_back(choppedUpText);
                // Start of next line
                choppedUpText = newLine;
                choppedUpText += curChar;
                curWidth = metrics.width(choppedUpText);

                // We are putting stuff onto the next line therefore the beginningOfLine flag should not be reset.
                beginningOfLine = false;
            }
        }
        else
        {
            // We CAN add this character without overflowing maxWidth...
            choppedUpText += curChar;
            curWidth = metrics.width(choppedUpText);

            beginningOfLine = false;
        }

        ++charPos;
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

    std::size_t charWidth(char c) const { return static_cast<std::size_t>(pFont->charWidth(c)); }
    std::size_t spacing() const { return static_cast<std::size_t>(pFont->spacing()); }

    std::size_t width(const std::string& text) const
    {
        const std::size_t s = spacing();
        std::size_t w = 0;
        for (std::size_t i = 0; i < text.size(); ++i)
        {
            w += charWidth(text[i]) + (i == 0 ? 0 : s);
        }
        return w;
    }

    std::size_t widthAfterAppend(const std::string& line, std::size_t currentWidth, char c) const
    {
        return currentWidth + charWidth(c) + (line.empty() ? 0 : spacing());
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

    std::size_t widthAfterAppend(const std::string& line, std::size_t, char c) const
    {
        std::string tmp = line;
        tmp += c;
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
