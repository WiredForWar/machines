/*
 * S C R L T E X T . H P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

/*
    MachGuiScrollableText

    A brief description of the class should go in here
*/

#pragma once

#include "gui/ScrollableList.hpp"
#include "gui/ResolvedUiString.hpp"

class GuiRoot;

class MachGuiScrollableText : public GuiSimpleScrollableList
// Canonical form revoked
{
public:
    struct ScrollBarSpacing
    {
        int gap{};
        int bottomInset{};
    };

    // The text bounds and scrollbar spacing are in menu artwork coordinates.
    static MachGuiScrollableText* createWithScrollBar(
        GuiDisplayable* pParent, const Gui::Box& textBounds, ScrollBarSpacing spacing);

    ~MachGuiScrollableText() override;

    void setText(const ResolvedUiString& text);

    void doDisplay() override;

    void CLASS_INVARIANT;

private:
    friend std::ostream& operator<<(std::ostream& o, const MachGuiScrollableText& t);

    MachGuiScrollableText(GuiDisplayable* pParent, const Gui::Box& box);
    MachGuiScrollableText(const MachGuiScrollableText&) = delete;
    MachGuiScrollableText& operator=(const MachGuiScrollableText&) = delete;

    // A GuiRoot such as MachGuiStartupScreens
    GuiRoot* pRootParent_;
};
