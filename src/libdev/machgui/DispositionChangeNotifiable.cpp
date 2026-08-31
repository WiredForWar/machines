/*
 * D I S P N O T I . C P P
 * (c) Charybdis Limited, 1999. All Rights Reserved
 */

//  Definitions of non-inline non-template methods and global functions

#include "gui/ResourceString.hpp"
#include "gui/Font.hpp"
#include "machgui/DispositionChangeNotifiable.hpp"
#include "machgui/Icons.hpp"
#include "machgui/Network/MultiplayerSession.hpp"
#include "machgui/InGameChatMessages.hpp"
#include "machlog/Controllers/Controller.hpp"
#include "machlog/Races.hpp"
#include "machgui/internal/strings.hpp"

MachGuiDispositionChangeNotifiable::MachGuiDispositionChangeNotifiable(
    const MachGui::MultiplayerSession& session, const MachGui::GameType& gameType)
    : session_(session)
    , gameType_(gameType)
{

    TEST_INVARIANT;
}

MachGuiDispositionChangeNotifiable::~MachGuiDispositionChangeNotifiable()
{
    TEST_INVARIANT;
}

void MachGuiDispositionChangeNotifiable::CLASS_INVARIANT
{
    INVARIANT(this != nullptr);
}

std::ostream& operator<<(std::ostream& o, const MachGuiDispositionChangeNotifiable& t)
{

    o << "MachGuiDispositionChangeNotifiable " << static_cast<const void*>(&t) << " start" << std::endl;
    o << "MachGuiDispositionChangeNotifiable " << static_cast<const void*>(&t) << " end" << std::endl;

    return o;
}

// virtual
void MachGuiDispositionChangeNotifiable::notifyGeneralDispositionChange()
{
}

// virtual
void MachGuiDispositionChangeNotifiable::notifySpecificDispositionChange(MachPhys::Race, MachPhys::Race)
{
}

// virtual
void MachGuiDispositionChangeNotifiable::notifyDispositionChangeToNoneAlly(
    MachPhys::Race checkRace,
    MachPhys::Race targetRace)
{
    doDisplay(IDS_DISPOSITION_TO_NONE_ALLY, checkRace, targetRace);
}

// virtual
void MachGuiDispositionChangeNotifiable::notifyDispositionChangeToAlly(
    MachPhys::Race checkRace,
    MachPhys::Race targetRace)
{
    doDisplay(IDS_DISPOSITION_TO_ALLY, checkRace, targetRace);
}

void MachGuiDispositionChangeNotifiable::doDisplay(Gui::StringId id, MachPhys::Race race1, MachPhys::Race race2)
{
    if (gameType_ == MachGui::MULTIGAME)
    {
        MachPhys::Race pcsRace = MachLogRaces::instance().playerRace();

        bool bothRacesAreAI = MachLogRaces::instance().controller(race1).type() == MachLogController::AI_CONTROLLER
            && MachLogRaces::instance().controller(race2).type() == MachLogController::AI_CONTROLLER;

        if (session_.gameSettings().broadcastAlliances_ || pcsRace == race1 || pcsRace == race2)
        {
            if (! bothRacesAreAI) // Never show computer to computer alliances
            {
                MachGuiInGameChatMessages::instance().addMessage(
                    Gui::formatResourceString(id, getDisplayName(race1), getDisplayName(race2)));
            }
        }
    }
}

std::string MachGuiDispositionChangeNotifiable::getDisplayName(MachPhys::Race race)
{
    const MachGui::MultiplayerSession::Roster& playerInfo = session_.players();
    std::string name;
    // find a match with race
    switch (race)
    {
        case MachPhys::RED:
            name = MachGui::Icon::text(MachGui::Icon::RaceRed);
            break;
        case MachPhys::GREEN:
            name = MachGui::Icon::text(MachGui::Icon::RaceGreen);
            break;
        case MachPhys::BLUE:
            name = MachGui::Icon::text(MachGui::Icon::RaceBlue);
            break;
        case MachPhys::YELLOW:
            name = MachGui::Icon::text(MachGui::Icon::RaceYellow);
            break;

        case MachPhys::N_RACES:
        case MachPhys::NORACE:
            break;
    }

    for (int i = 0; i < 4; ++i)
        if (playerInfo[i].race_ == race)
        {
            if (playerInfo[i].status_ == MachGui::MultiplayerSession::PlayerInfo::HUMAN
                || playerInfo[i].status_ == MachGui::MultiplayerSession::PlayerInfo::CONNECTION_LOST)
            {
                name += playerInfo[i].playerName_;
            }
            else
            {
                name += GuiResourceString(IDS_MENU_STSCOMPUTER).asString();
            }
        }
    return name;
}

/* End DISPNOTI.CPP *************************************************/
