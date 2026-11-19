#include "machgui/ui/SettingsLayout.hpp"

#include "machgui/DropDownListBoxCreator.hpp"
#include "machgui/gui.hpp"
#include "machgui/ui/Text.hpp"

#include "gui/Container.hpp"
#include "gui/ResourceString.hpp"

namespace MachGui::Menu
{

SettingsLayout::SettingsLayout(GuiContainer& panel, MachGuiStartupScreens& startup)
    : GuiGridLayout(0, menuScaleFactor())
    , panel_(panel)
    , startup_(startup)
    , columnWidth_(panel.width() / 2)
{
    setColumnMinimumWidth(0, columnWidth_);
    setColumnMinimumWidth(1, columnWidth_);
}

MachGuiDropDownListBoxCreator& SettingsLayout::addSetting(
    Gui::StringId label, const GuiStrings& choices, int currentIndex)
{
    auto* pSelector = new MachGuiDropDownListBoxCreator(&panel_, &startup_, columnWidth_, true);
    pSelector->setAvailText(choices);
    pSelector->setCurrentIndex(currentIndex);
    addSetting(label, *pSelector);
    return *pSelector;
}

void SettingsLayout::addSetting(Gui::StringId label, MachGuiDropDownListBoxCreator& selector)
{
    const std::size_t row = rowCount();
    MachGuiText* pLabel = new MachGuiText(&panel_, columnWidth_, GuiResourceString(label).asString());
    pLabel->setTextOffset(Gui::Coord(1, 1) * menuScaleFactor());
    add(pLabel, row, 0, Gui::AlignTop);
    add(&selector, row, 1, Gui::AlignTop);
}

int SettingsLayout::columnWidth() const
{
    return columnWidth_;
}

} // namespace MachGui::Menu
