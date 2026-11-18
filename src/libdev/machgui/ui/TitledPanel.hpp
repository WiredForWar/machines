#pragma once

#include "gui/gui.hpp"

#include <cstddef>

class GuiContainer;
class GuiDisplayable;
class MachGuiSingleSelectionListBox;
class ResolvedUiString;

namespace MachGui::Menu
{

// Returns the content area below the heading. The bounds are in menu artwork coordinates.
GuiContainer* addTitledPanel(
    GuiDisplayable* pParent,
    const Gui::Box& bounds,
    const ResolvedUiString& heading,
    int headingPadding = 2,
    int headingGap = 0);

struct TitledSelectionListOptions
{
    enum class ScrollBar
    {
        NONE,
        BESIDE_LIST,
        BESIDE_PANEL,
    };

    ScrollBar scrollBar{ScrollBar::NONE};
    std::size_t scrollIncrement{1};
    int headingPadding{2};
    int headingGap{};
};

MachGuiSingleSelectionListBox* addTitledSelectionList(
    GuiDisplayable* pParent,
    const Gui::Box& bounds,
    const ResolvedUiString& heading,
    TitledSelectionListOptions options = {});

} // namespace MachGui::Menu
