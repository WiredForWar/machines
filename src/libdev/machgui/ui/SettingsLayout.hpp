#pragma once

#include "gui/Layout.hpp"
#include "gui/StringId.hpp"

#include <initializer_list>
#include <string>

class GuiContainer;
class MachGuiDropDownListBoxCreator;
class MachGuiStartupScreens;

namespace MachGui::Menu
{

class SettingsLayout : public GuiGridLayout
{
public:
    SettingsLayout(GuiContainer& panel, MachGuiStartupScreens& startup);

    MachGuiDropDownListBoxCreator* addSetting(
        Gui::StringId label, std::initializer_list<Gui::StringId> choices, const std::string& currentText);
    void addSetting(Gui::StringId label, MachGuiDropDownListBoxCreator& selector);

    int columnWidth() const;

private:
    GuiContainer& panel_;
    MachGuiStartupScreens& startup_;
    int columnWidth_{};
};

} // namespace MachGui::Menu
