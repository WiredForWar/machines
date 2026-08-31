/*
 * E D I T B O X . C P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

//  Definitions of non-inline non-template methods and global functions

#include "gui/EditBox.hpp"
#include "gui/GuiPainter.hpp"
#include "gui/Event.hpp"
#include "gui/Manager.hpp"
#include "device/Time.hpp"
#include "device/ButtonEvent.hpp"
#include "render/Font.hpp"

#include <cctype>

GuiSingleLineEditBox::GuiSingleLineEditBox(GuiDisplayable* pParent, const Gui::Box& box)
    : GuiDisplayable(pParent, box)
    , showCaret_(true)
    , backgroundColour_(Gui::BLACK())
    , caretColour_(Gui::WHITE())
    , dontUpdate_(true)
    , borderColour_(Gui::WHITE())
{
}

GuiSingleLineEditBox::GuiSingleLineEditBox(
    GuiDisplayable* pParent,
    const Gui::Box& box,
    const Ren::Font& font,
    const Ren::TextOptions& options)
    : GuiSingleLineEditBox(pParent, box)
{
    ttfFont_ = &font;
    textOptions_ = options;
}

GuiSingleLineEditBox::GuiSingleLineEditBox(GuiDisplayable* pParent, const Gui::Box& box, const GuiBmpFont& font)
    : GuiSingleLineEditBox(pParent, box)
{
    font_ = font;
    TEST_INVARIANT;
}

GuiSingleLineEditBox::~GuiSingleLineEditBox()
{
    TEST_INVARIANT;
}

void GuiSingleLineEditBox::CLASS_INVARIANT
{
    INVARIANT(this != nullptr);
}

std::ostream& operator<<(std::ostream& o, const GuiSingleLineEditBox& t)
{

    o << "GuiSingleLineEditBox " << static_cast<const void*>(&t) << " start" << std::endl;
    o << "GuiSingleLineEditBox " << static_cast<const void*>(&t) << " end" << std::endl;

    return o;
}

int GuiSingleLineEditBox::textOffset() const
{
    return border_ ? 2 * Gui::uiScaleFactor() : 0;
}

Gui::XCoord GuiSingleLineEditBox::textWidth(std::string_view text) const
{
    if (ttfFont_)
        return ttfFont_->horizontalAdvance(text, textOptions_);

    return font_.horizontalAdvance(text);
}

std::size_t GuiSingleLineEditBox::characterIndexAt(Gui::XCoord x) const
{
    const std::string_view fullView(text_);

    Gui::XCoord before = textWidth({});
    for (std::size_t index = 1; index <= fullView.length(); ++index)
    {
        const Gui::XCoord after = textWidth(fullView.substr(0, index));

        // The half of the character x fell in says which of its two sides to take.
        if (x < (before + after) / 2)
            return index - 1;

        before = after;
    }

    return fullView.length();
}

void GuiSingleLineEditBox::updateTextViews()
{
    if (cursorIndex_ > text_.length())
        cursorIndex_ = text_.length();

    std::string_view fullView(text_);
    leftTextView_ = fullView.substr(0, cursorIndex_);
    rightTextView_ = fullView.substr(cursorIndex_);

    caretPos_ = textWidth(leftTextView_);

    const int maxCaret = maxWidth() - (border_ ? 5 : 1);
    if (caretPos_ > maxCaret)
        caretPos_ = maxCaret;
}

// virtual
void GuiSingleLineEditBox::doDisplay()
{
    drawBackground();

    int offset = textOffset();

    Ren::Point startText = Ren::Point(absoluteBoundary().left() + offset, absoluteBoundary().top() + offset);

    GuiPainter& painter = GuiPainter::instance();

    if (ttfFont_)
    {
        painter.drawText(text(), startText, *ttfFont_, textOptions_);
    }
    else
    {
        painter.drawText(text(), startText, font_, maxWidth());
    }

    if (GuiManager::instance().charFocusExists() && &GuiManager::instance().charFocus() == this
        && showCaret_ && isEnabled()) // Only show caret if we have focus
    {
        painter.line(
            Ren::Point(absoluteBoundary().left() + caretPos_ + offset, absoluteBoundary().top() + offset),
            Ren::Point(absoluteBoundary().left() + caretPos_ + offset, absoluteBoundary().bottom() - offset),
            caretColour_,
            1 * Gui::uiScaleFactor());
    }

    if (border_)
    {
        painter.hollowRectangle(absoluteBoundary(), borderColour_, 1 * Gui::uiScaleFactor());
    }
}

void GuiSingleLineEditBox::update()
{
    double time = DevTime::instance().time();
    int itime = time * 2;

    bool newShowCaret = itime % 2;
    if (! dontUpdate_ && newShowCaret != showCaret_)
    {
        showCaret_ = newShowCaret;
        changed();
    }

    dontUpdate_ = false;
}

// virtual
bool GuiSingleLineEditBox::doHandleCharEvent(const GuiCharEvent& e)
{
    if (!isEnabled())
        return false;

    // Check that char is usable
    if (ttfFont_)
    {
        if (ttfFont_->charWidth(e.getChar()) <= 0)
            return false;
    }
    else
    {
        // A typed key arrives as one byte, which is its own character for everything this
        // box accepts.
        const std::optional<Ren::BmpFontGlyph> art
            = font_.glyph(static_cast<unsigned char>(e.getChar()));
        if (!art || art->width == 0)
            return false;
    }

    // Check to see if adding this character is allowed, i.e. length of string will
    // be less than or equal to maxChars_ ( maximum length of string allowed ).
    if (text_.length() < maxChars_ || maxChars_ == 0)
    {
        text_.insert(cursorIndex_, 1, e.getChar());
        ++cursorIndex_;

        onTextChanged();
    }

    return true;
}

// virtual
bool GuiSingleLineEditBox::doHandleKeyEvent(const GuiKeyEvent& e)
{
    bool processed = false;

    if (e.buttonEvent().action() == DevButtonEvent::PRESS)
    {
        const bool ctrl = e.isCtrlPressed();
        processed = true;
        switch (e.buttonEvent().scanCode())
        {
            case Device::KeyCode::LEFT_ARROW:
                ctrl ? wordLeftEvent() : leftArrowEvent();
                break;
            case Device::KeyCode::RIGHT_ARROW:
                ctrl ? wordRightEvent() : rightArrowEvent();
                break;
            case Device::KeyCode::BACK_SPACE:
                ctrl ? deleteWordBackwardEvent() : backspaceEvent();
                break;
            case Device::KeyCode::DELETE:
                ctrl ? deleteWordForwardEvent() : deleteEvent();
                break;
            case Device::KeyCode::HOME:
                homeEvent();
                break;
            case Device::KeyCode::END:
                endEvent();
                break;
            default:
                processed = false;
                break;
        }
    }

    return processed;
}

std::size_t GuiSingleLineEditBox::cursorPosition() const
{
    return cursorIndex_;
}

void GuiSingleLineEditBox::setCursorPosition(std::size_t position)
{
    if (position > text_.length())
        position = text_.length();

    if (position == cursorIndex_)
        return;

    cursorIndex_ = position;
    updateTextViews();
    forceRedraw();
}

void GuiSingleLineEditBox::leftArrowEvent()
{
    if (cursorIndex_ > 0)
        setCursorPosition(cursorIndex_ - 1);
}

void GuiSingleLineEditBox::rightArrowEvent()
{
    setCursorPosition(cursorIndex_ + 1);
}

void GuiSingleLineEditBox::homeEvent()
{
    setCursorPosition(0);
}

void GuiSingleLineEditBox::endEvent()
{
    setCursorPosition(text_.length());
}

void GuiSingleLineEditBox::backspaceEvent()
{
    // Check to see if were not already at the beginning of the edit box
    if (cursorIndex_ > 0)
    {
        char c = text_[cursorIndex_ - 1];
        text_.erase(cursorIndex_ - 1, 1);
        --cursorIndex_;

        onTextChanged();
    }
}

void GuiSingleLineEditBox::deleteEvent()
{
    // Check to see if were not already at the end of the edit box
    if (cursorIndex_ < text_.length())
    {
        text_.erase(cursorIndex_, 1);
        onTextChanged();
    }
}

std::size_t GuiSingleLineEditBox::wordBoundaryLeft() const
{
    if (cursorIndex_ == 0)
        return 0;

    std::size_t pos = cursorIndex_;
    // Skip non-alnum characters
    while (pos > 0 && !std::isalnum(static_cast<unsigned char>(text_[pos - 1])))
        --pos;
    // Skip alnum characters
    while (pos > 0 && std::isalnum(static_cast<unsigned char>(text_[pos - 1])))
        --pos;
    return pos;
}

std::size_t GuiSingleLineEditBox::wordBoundaryRight() const
{
    const std::size_t len = text_.length();
    if (cursorIndex_ >= len)
        return len;

    std::size_t pos = cursorIndex_;
    // Skip non-alnum characters
    while (pos < len && !std::isalnum(static_cast<unsigned char>(text_[pos])))
        ++pos;
    // Skip alnum characters
    while (pos < len && std::isalnum(static_cast<unsigned char>(text_[pos])))
        ++pos;
    return pos;
}

void GuiSingleLineEditBox::wordLeftEvent()
{
    setCursorPosition(wordBoundaryLeft());
}

void GuiSingleLineEditBox::wordRightEvent()
{
    setCursorPosition(wordBoundaryRight());
}

void GuiSingleLineEditBox::deleteWordBackwardEvent()
{
    const std::size_t boundary = wordBoundaryLeft();
    if (boundary < cursorIndex_)
    {
        text_.erase(boundary, cursorIndex_ - boundary);
        cursorIndex_ = boundary;
        onTextChanged();
    }
}

void GuiSingleLineEditBox::deleteWordForwardEvent()
{
    const std::size_t boundary = wordBoundaryRight();
    if (boundary > cursorIndex_)
    {
        text_.erase(cursorIndex_, boundary - cursorIndex_);
        onTextChanged();
    }
}

void GuiSingleLineEditBox::onTextChanged()
{
    updateTextViews();
    forceRedraw();

    // Keep a copy: the callback can destroy this object.
    Callback callback = textChangedCallback_;
    if (callback)
    {
        callback(this);
    }
}

void GuiSingleLineEditBox::forceRedraw()
{
    // Redraw edit box
    showCaret_ = true;
    dontUpdate_ = true;
    changed();
}

void GuiSingleLineEditBox::setText(const std::string& newText)
{
    PRE(maxChars_ ? newText.length() <= maxChars_ : true);

    text_ = newText;
    cursorIndex_ = 0;

    onTextChanged();
}

std::string GuiSingleLineEditBox::text() const
{
    return text_;
}

// virtual
void GuiSingleLineEditBox::drawBackground()
{
    GuiPainter::instance().filledRectangle(absoluteBoundary(), backgroundColour_);
}

void GuiSingleLineEditBox::maxChars(size_t newMaxChars)
{
    maxChars_ = newMaxChars;
}

void GuiSingleLineEditBox::backgroundColour(const GuiColour& colour)
{
    backgroundColour_ = colour;
}

void GuiSingleLineEditBox::caretColour(const GuiColour& colour)
{
    caretColour_ = colour;
}

void GuiSingleLineEditBox::clear()
{
    setText({});
}

void GuiSingleLineEditBox::setTextChangedCallback(Callback callback)
{
    textChangedCallback_ = callback;
}

void GuiSingleLineEditBox::border(bool b)
{
    border_ = b;
}

void GuiSingleLineEditBox::borderColour(const GuiColour& colour)
{
    borderColour_ = colour;
}

void GuiSingleLineEditBox::doHandleMouseClickEvent(const GuiMouseEvent& rel)
{
    GuiManager::instance().charFocus(this);

    if (rel.leftButton() != Gui::PRESSED)
        return;

    setCursorPosition(characterIndexAt(static_cast<Gui::XCoord>(rel.coord().x()) - textOffset()));
}

std::string_view GuiSingleLineEditBox::leftText() const
{
    return leftTextView_;
}

std::string_view GuiSingleLineEditBox::rightText() const
{
    return rightTextView_;
}

Gui::XCoord GuiSingleLineEditBox::caretPos() const
{
    return caretPos_;
}

bool GuiSingleLineEditBox::showCaret() const
{
    return showCaret_;
}

const GuiColour& GuiSingleLineEditBox::caretColour() const
{
    return caretColour_;
}

// virtual
int GuiSingleLineEditBox::maxWidth() const
{
    return width();
}

/* End EDITBOX.CPP **************************************************/
