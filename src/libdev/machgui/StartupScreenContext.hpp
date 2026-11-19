/*
 * S T A R T C T X . H P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

/*
    MachGuiStartupScreenContext

    A brief description of the class should go in here
*/

#ifndef _MACHGUI_STARTCTX_HPP
#define _MACHGUI_STARTCTX_HPP

#include "base/base.hpp"

class GuiKeyEvent;
class MachGuiStartupScreens;

class MachGuiStartupScreenContext
// Canonical form revoked
{
public:
    explicit MachGuiStartupScreenContext(MachGuiStartupScreens* pStartupScreens);
    virtual ~MachGuiStartupScreenContext();

    // Called every frame.
    virtual void update();

    virtual void leavingMenu();

    // Called if the startup screens does not use the GuiKeyEvent.
    virtual bool doHandleKeyEvent(const GuiKeyEvent&);

    void CLASS_INVARIANT;

protected:
    MachGuiStartupScreens* pStartupScreens_;

    std::pair<int, int> getBackdropTopLeft();
    void changeBackdrop(const std::string& newBackdrop);

private:
    friend std::ostream& operator<<(std::ostream& o, const MachGuiStartupScreenContext& t);

    MachGuiStartupScreenContext(const MachGuiStartupScreenContext&) = delete;
    MachGuiStartupScreenContext& operator=(const MachGuiStartupScreenContext&) = delete;
};

#endif

/* End STARTCTX.HPP *************************************************/
