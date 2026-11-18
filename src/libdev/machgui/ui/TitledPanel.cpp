#include "machgui/ui/TitledPanel.hpp"

#include "machgui/SingleSelectionListBox.hpp"
#include "machgui/SingleSelectionListBoxItem.hpp"
#include "machgui/gui.hpp"
#include "machgui/ui/MenuStyle.hpp"
#include "machgui/ui/MenuText.hpp"
#include "machgui/ui/VerticalScrollBar.hpp"

#include "gui/Container.hpp"
#include "gui/Layout.hpp"

#include "render/Font.hpp"

#include <memory>

namespace MachGui::Menu
{

GuiContainer* addTitledPanel(
    GuiDisplayable* pParent,
    const Gui::Box& bounds,
    const ResolvedUiString& heading,
    int headingPadding,
    int headingGap)
{
    const auto scale = MachGui::menuScaleFactor();
    auto* pPanel = new GuiContainer(pParent, bounds * scale);
    const auto& headingFont = font();
    const auto headingHeight = headingFont.height() + headingPadding * scale;
    auto* pHeading = new MachGuiMenuText(
        pPanel,
        Gui::Box(0, 0, pPanel->width(), headingHeight),
        heading,
        headingFont,
        menuLightTextOptions(),
        Gui::AlignLeft);

    const auto gap = static_cast<std::size_t>(headingGap * scale);
    auto pLayout = std::make_unique<GuiGridLayout>(0, gap);
    pLayout->add(pHeading, 0, 0);
    pLayout->setRowMinimumHeight(0, headingHeight);

    const auto contentHeight = pPanel->height() - pLayout->sizeHint().height() - gap;
    auto* pContent = new GuiContainer(pPanel, Gui::Box(0, 0, pPanel->width(), contentHeight));
    pLayout->add(pContent, 1, 0);
    pPanel->setLayout(std::move(pLayout));
    return pContent;
}

MachGuiSingleSelectionListBox* addTitledSelectionList(
    GuiDisplayable* pParent,
    const Gui::Box& bounds,
    const ResolvedUiString& heading,
    TitledSelectionListOptions options)
{
    using ScrollBar = TitledSelectionListOptions::ScrollBar;
    const auto scale = MachGui::menuScaleFactor();
    auto* pContent = addTitledPanel(pParent, bounds, heading, options.headingPadding, options.headingGap);
    const auto scrollBarSpace = options.scrollBar == ScrollBar::NONE ? 0 : 17 * scale;
    const auto listWidth = pContent->width() - scrollBarSpace;
    auto* pList = new MachGuiSingleSelectionListBox(
        pContent,
        Gui::Box(0, 0, listWidth, pContent->height()),
        listWidth,
        MachGuiSingleSelectionListBoxItem::reqHeight(),
        options.scrollIncrement);

    if (options.scrollBar == ScrollBar::BESIDE_LIST)
    {
        MachGuiVerticalScrollBar::createWholeBar(pContent, Gui::Coord(listWidth, 0), pContent->height(), pList);
    }
    else if (options.scrollBar == ScrollBar::BESIDE_PANEL)
    {
        const auto panel = bounds * scale;
        MachGuiVerticalScrollBar::createWholeBar(
            pParent, panel.minCorner() + Gui::Coord(listWidth, 0), panel.height(), pList);
    }

    return pList;
}

} // namespace MachGui::Menu
