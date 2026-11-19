/*
 * M S G B O X . H P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

#pragma once

#include "machgui/Animation.hpp"

#include "gui/Displayable.hpp"
#include "base/base.hpp"

#include <functional>
#include <string>

class GuiRoot;

class MachGuiMessageBox : public GuiDisplayable
// Canonical form revoked
{
public:
    enum MBType
    {
        MBOK,
        MBOKCANCEL,
        MBYESNO
    };

    using Response = std::function<void(bool)>;

    MachGuiMessageBox(GuiRoot& parent, const std::string& text, MBType type, const Response& respond);

    void CLASS_INVARIANT;

    void update();
    const GuiBitmap& image() const;

protected:
    void doDisplay() override;

private:
    friend std::ostream& operator<<(std::ostream& o, const MachGuiMessageBox& t);

    MachGuiMessageBox(const MachGuiMessageBox&) = delete;
    MachGuiMessageBox& operator=(const MachGuiMessageBox&) = delete;

    void displayButtons(const Response& respond);
    static SysPathName animationFile(MBType);

    // Data members...
    MachGuiAnimations animations_;
    MBType mbType_;
    GuiRoot& parent_;
};

/* End MSGBOX.HPP ***************************************************/
