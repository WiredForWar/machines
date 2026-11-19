/*
 * M E N U B U T N . H P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

/*
    MachGuiMenuButton

    A brief description of the class should go in here
*/

#pragma once

#include "gui/Displayable.hpp"

#include <functional>

class MachGuiMenuButton
    : public GuiDisplayable
// Canonical form revoked
{
public:
    using Action = std::function<void()>;

    MachGuiMenuButton(GuiDisplayable* pParent, const Gui::Box& box, unsigned int stringId, Action action);

    ~MachGuiMenuButton() override;

    void CLASS_INVARIANT;

    bool highlighted() const;
    uint stringId() const;

    // Inherited from GuiDisplayable...
    bool executeControl() override;
    // PRE( hasFocus() );
    // PRE( isEnabled() );

    void hasFocus(bool) override;

protected:
    void doHandleMouseClickEvent(const GuiMouseEvent& rel) override;
    void doHandleMouseExitEvent(const GuiMouseEvent& rel) override;
    void doHandleMouseEnterEvent(const GuiMouseEvent& rel) override;
    void doDisplay() override;

    // A button being switched off is not being pressed or pointed at any more.
    void doEnabledChanged() override;

private:
    friend std::ostream& operator<<(std::ostream& o, const MachGuiMenuButton& t);

    MachGuiMenuButton(const MachGuiMenuButton&) = delete;
    MachGuiMenuButton& operator=(const MachGuiMenuButton&) = delete;

    void activate();

    unsigned int stringId_{};
    bool highlighted_{};
    bool flash_{};
    Action action_{};
};
