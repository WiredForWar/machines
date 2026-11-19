/*
 * C T X H O T K Y . H P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

/*
    MachGuiCtxHotKeys

    A brief description of the class should go in here
*/

#ifndef _MACHGUI_CTXHOTKY_HPP
#define _MACHGUI_CTXHOTKY_HPP

#include "machgui/GameMenuContext.hpp"

namespace MachGui
{
class MenuAnimations;
}

class MachGuiCtxHotKeys : public MachGui::GameMenuContext
// Canonical form revoked
{
public:
    MachGuiCtxHotKeys(
        GuiRoot* pMenuRoot,
        MachGui::MenuNavigation& navigation,
        MachGui::MenuAnimations& media);
    ~MachGuiCtxHotKeys() override;

    void CLASS_INVARIANT;

    void update() override;

private:
    friend std::ostream& operator<<(std::ostream& o, const MachGuiCtxHotKeys& t);

    MachGuiCtxHotKeys(const MachGuiCtxHotKeys&) = delete;
    MachGuiCtxHotKeys& operator=(const MachGuiCtxHotKeys&) = delete;

    void readHotkeyData(const std::string& hotKeyDataFileName, std::string& hotkeyString, uint& linesInString);
    MachGui::MenuAnimations& media_;
};

#endif

/* End CTXHOTKY.HPP *************************************************/
