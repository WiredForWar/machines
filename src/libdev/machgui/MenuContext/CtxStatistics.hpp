/*
 * C T X S T A T S . H P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

/*
    MachGuiCtxStatistics

    A brief description of the class should go in here
*/

#ifndef _MACHGUI_CTXSTATS_HPP
#define _MACHGUI_CTXSTATS_HPP

#include "base/base.hpp"
#include "machgui/GameMenuContext.hpp"
#include "ctl/PtrVector.hpp"

class MachGuiStatistics;

namespace MachGui
{
class MultiplayerSession;
class MenuAnimations;
}

class MachGuiCtxStatistics : public MachGui::GameMenuContext
// Canonical form revoked
{
public:
    MachGuiCtxStatistics(
        GuiRoot* pMenuRoot,
        MachGui::MenuNavigation& navigation,
        MachGui::MenuAnimations& media,
        const MachGui::MultiplayerSession& session);
    ~MachGuiCtxStatistics() override;

    void CLASS_INVARIANT;

    void update() override;

private:
    friend std::ostream& operator<<(std::ostream& o, const MachGuiCtxStatistics& t);

    MachGuiCtxStatistics(const MachGuiCtxStatistics&) = delete;
    MachGuiCtxStatistics& operator=(const MachGuiCtxStatistics&) = delete;

    using Statistics = ctl_pvector<MachGuiStatistics>;
    Statistics statistics_;
    int delayBarsGrowth_;
};

#endif

/* End CTXSTATS.HPP *************************************************/
