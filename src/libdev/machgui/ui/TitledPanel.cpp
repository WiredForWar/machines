#include "machgui/ui/TitledPanel.hpp"

#include "machgui/SingleSelectionListBox.hpp"
#include "machgui/SingleSelectionListBoxItem.hpp"
#include "machgui/gui.hpp"
#include "machgui/ui/MenuStyle.hpp"
#include "machgui/ui/MenuText.hpp"

#include "gui/Container.hpp"
#include "gui/Layout.hpp"

#include "render/Font.hpp"

#include <memory>

namespace MachGui::Menu
{

GuiContainer* addTitledPanel(
    GuiDisplayable* pParent, const Gui::Box& bounds, const ResolvedUiString& heading, int headingPadding)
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

    auto pLayout = std::make_unique<GuiGridLayout>();
    pLayout->add(pHeading, 0, 0);
    pLayout->setRowMinimumHeight(0, headingHeight);

    const auto contentHeight = pPanel->height() - pLayout->sizeHint().height();
    auto* pContent = new GuiContainer(pPanel, Gui::Box(0, 0, pPanel->width(), contentHeight));
    pLayout->add(pContent, 1, 0);
    pPanel->setLayout(std::move(pLayout));
    return pContent;
}

MachGuiSingleSelectionListBox* addTitledSelectionList(
    GuiDisplayable* pParent, const Gui::Box& bounds, const ResolvedUiString& heading)
{
    auto* pContent = addTitledPanel(pParent, bounds, heading);
    return new MachGuiSingleSelectionListBox(
        pContent,
        Gui::Box(Gui::Coord{}, pContent->size()),
        pContent->width(),
        MachGuiSingleSelectionListBoxItem::reqHeight(),
        1);
}

} // namespace MachGui::Menu
