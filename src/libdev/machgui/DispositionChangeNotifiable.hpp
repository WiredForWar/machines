/*
 * D I S P N O T I . H P P
 * (c) Charybdis Limited, 1999. All Rights Reserved
 */

/*
    MachGuiDispositionChangeNotifiable

    A brief description of the class should go in here
*/

#ifndef _MACHGUI_DISPNOTI_HPP
#define _MACHGUI_DISPNOTI_HPP

#include "machgui/GameType.hpp"

#include "base/base.hpp"
#include "gui/StringId.hpp"
#include "machlog/World/DispositionNotifiable.hpp"

namespace MachGui
{
class MultiplayerSession;
}

class MachGuiDispositionChangeNotifiable : public MachLogDispositionChangeNotifiable
// Canonical form revoked
{
public:
    MachGuiDispositionChangeNotifiable(const MachGui::MultiplayerSession& session, const MachGui::GameType& gameType);

    ~MachGuiDispositionChangeNotifiable() override;

    void notifyGeneralDispositionChange() override;
    // one of these is generated for the actual specifics of a race
    void notifySpecificDispositionChange(MachPhys::Race, MachPhys::Race) override;
    // This is called when a class changes disposition to move to enemy or neutral, if they started as ally
    void notifyDispositionChangeToNoneAlly(MachPhys::Race, MachPhys::Race) override;
    // This is called when a class changes disposition to move to ally, if they started as non-ally
    void notifyDispositionChangeToAlly(MachPhys::Race, MachPhys::Race) override;

    void CLASS_INVARIANT;

private:
    friend std::ostream& operator<<(std::ostream& o, const MachGuiDispositionChangeNotifiable& t);

    void doDisplay(Gui::StringId id, MachPhys::Race race1, MachPhys::Race race2);
    std::string getDisplayName(MachPhys::Race race);

    MachGuiDispositionChangeNotifiable(const MachGuiDispositionChangeNotifiable&) = delete;
    MachGuiDispositionChangeNotifiable& operator=(const MachGuiDispositionChangeNotifiable&) = delete;

    const MachGui::MultiplayerSession& session_;
    const MachGui::GameType& gameType_;
};

#endif

/* End DISPNOTI.HPP *************************************************/
