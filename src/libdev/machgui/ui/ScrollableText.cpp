/*
 * S C R L T E X T . C P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

//  Definitions of non-inline non-template methods and global functions

#include "machgui/ui/ScrollableText.hpp"

#include "machgui/gui.hpp"
#include "machgui/ui/MenuStyle.hpp"
#include "machgui/ui/MenuText.hpp"
#include "machgui/ui/Text.hpp"
#include "machgui/ui/VerticalScrollBar.hpp"

#include "gui/Container.hpp"
#include "gui/Font.hpp"
#include "gui/Layout.hpp"
#include "gui/Root.hpp"
#include "gui/ScrollButton.hpp"

#include "base/Diag.hpp"

#include <algorithm>
#include <memory>

static const std::string &fontName = MachGui::Menu::smallFontLight();

MachGuiScrollableText* MachGuiScrollableText::createWithScrollBar(
    GuiDisplayable* pParent, const Gui::Box& textBounds, ScrollBarSpacing spacing)
{
    const auto scale = MachGui::menuScaleFactor();
    const auto textBox = textBounds * scale;
    const auto barWidth = std::max(
        GuiScrollButton::sizeFor(MachGui::menuScrollUpBmp()).width(),
        GuiScrollButton::sizeFor(MachGui::menuScrollDownBmp()).width());
    const auto gap = spacing.gap * scale;
    auto* pPanel = new GuiContainer(
        pParent, Gui::Box(textBox.minCorner(), textBox.width() + gap + barWidth, textBox.height()));
    auto* pText = new MachGuiScrollableText(pPanel, Gui::Box(Gui::Coord{}, textBox.size()));

    const auto barHeight = textBox.height() - spacing.bottomInset * scale;
    auto* pBar = new GuiContainer(pPanel, Gui::Box(0, 0, barWidth, barHeight));
    MachGuiVerticalScrollBar::createWholeBar(pBar, Gui::Coord{}, barHeight, pText);

    auto pLayout = std::make_unique<GuiGridLayout>(gap);
    pLayout->add(pText, 0, 0);
    pLayout->add(pBar, 0, 1, Gui::AlignTop);
    pPanel->setLayout(std::move(pLayout));
    return pText;
}

MachGuiScrollableText::MachGuiScrollableText(GuiDisplayable* pParent, const Gui::Box& box)
    : GuiSimpleScrollableList(
        pParent,
        box,
        1000,
        Gui::getFont(fontName).height() + 1 * MachGui::menuScaleFactor(),
        1)
{
    pRootParent_ = static_cast<GuiRoot*>(pParent->findRoot(this));
    TEST_INVARIANT;
}

void MachGuiScrollableText::setText(const ResolvedUiString& text)
{
    deleteAllChildren();

    strings linesOfText = MachGuiMenuText::chopUpText(text, width(), Gui::getFont(fontName));

    for (auto iter = linesOfText.begin(); iter != linesOfText.end(); ++iter)
    {
        const std::string &lineOfText = *iter;

        NEIL_STREAM(lineOfText << std::endl);

        if (strncasecmp(&lineOfText.c_str()[0], "<w>", 3) == 0)
        {
            new MachGuiText(this, width(), &lineOfText.c_str()[3], fontName);
        }
        else
        {
            new MachGuiText(this, width(), lineOfText);
        }
    }

    childrenUpdated();
}

MachGuiScrollableText::~MachGuiScrollableText()
{
    TEST_INVARIANT;
}

void MachGuiScrollableText::CLASS_INVARIANT
{
    INVARIANT(this != nullptr);
}

std::ostream& operator<<(std::ostream& o, const MachGuiScrollableText& t)
{

    o << "MachGuiScrollableText " << static_cast<const void*>(&t) << " start" << std::endl;
    o << "MachGuiScrollableText " << static_cast<const void*>(&t) << " end" << std::endl;

    return o;
}

// virtual
void MachGuiScrollableText::doDisplay()
{
}

/* End SCRLTEXT.CPP *************************************************/
