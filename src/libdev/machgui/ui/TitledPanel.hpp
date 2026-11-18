#pragma once

#include "gui/gui.hpp"

class GuiContainer;
class GuiDisplayable;
class MachGuiSingleSelectionListBox;
class ResolvedUiString;

namespace MachGui::Menu
{

// Returns the content area below the heading. The bounds are in menu artwork coordinates.
GuiContainer* addTitledPanel(
    GuiDisplayable* pParent, const Gui::Box& bounds, const ResolvedUiString& heading, int headingPadding = 2);

MachGuiSingleSelectionListBox* addTitledSelectionList(
    GuiDisplayable* pParent, const Gui::Box& bounds, const ResolvedUiString& heading);

} // namespace MachGui::Menu
