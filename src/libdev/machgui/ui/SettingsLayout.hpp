#pragma once

#include "machgui/DropDownListBoxCreator.hpp"

#include "gui/Layout.hpp"
#include "gui/StringId.hpp"

#include <array>
#include <utility>

class GuiContainer;
class MachGuiStartupScreens;

namespace MachGui::Menu
{

class SettingsLayout : public GuiGridLayout
{
public:
    SettingsLayout(GuiContainer& panel, MachGuiStartupScreens& startup);

    template<typename T, std::size_t N>
    void addSetting(Gui::StringId label, const std::array<std::pair<T, Gui::StringId>, N>& choices, T& value)
    {
        GuiStrings strings;
        strings.reserve(N);
        int currentIndex = -1;
        for (const auto& [choice, labelId] : choices)
        {
            if (choice == value)
                currentIndex = static_cast<int>(strings.size());
            strings.push_back(GuiResourceString(labelId).asString());
        }

        MachGuiDropDownListBoxCreator& selector = addSetting(label, strings, currentIndex);
        selector.setCurrentIndexChangedCallback([&selector, &value, choices] {
            const int index = selector.currentIndex();
            if (index >= 0)
                value = choices[index].first;
        });
    }
    void addSetting(Gui::StringId label, MachGuiDropDownListBoxCreator& selector);

    int columnWidth() const;

private:
    MachGuiDropDownListBoxCreator& addSetting(Gui::StringId label, const GuiStrings& choices, int currentIndex);

    GuiContainer& panel_;
    MachGuiStartupScreens& startup_;
    int columnWidth_{};
};

} // namespace MachGui::Menu
