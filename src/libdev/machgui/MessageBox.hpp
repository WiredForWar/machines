/*
 * M S G B O X . H P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

#pragma once

#include "machgui/Animation.hpp"

#include "gui/Displayable.hpp"
#include "gui/ResourceString.hpp"

#include "base/base.hpp"

class MachGuiStartupScreens;
class GuiImage;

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

    MachGuiMessageBox(MachGuiStartupScreens*, uint stringResId, MBType);
    MachGuiMessageBox(MachGuiStartupScreens*, uint stringResId, MBType, const GuiStrings&);
    ~MachGuiMessageBox() override;

    void CLASS_INVARIANT;

    void update();
    const GuiBitmap& image() const;

protected:
    void doDisplay() override;

private:
    friend std::ostream& operator<<(std::ostream& o, const MachGuiMessageBox& t);

    MachGuiMessageBox(const MachGuiMessageBox&) = delete;
    MachGuiMessageBox& operator=(const MachGuiMessageBox&) = delete;

    void displayButtons(MachGuiStartupScreens*);
    static SysPathName animationFile(MBType);

    // Data members...
    MachGuiAnimations animations_;
    MBType mbType_;
    MachGuiStartupScreens* pStartupScreens_;
};

/* End MSGBOX.HPP ***************************************************/
