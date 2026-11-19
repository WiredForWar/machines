#pragma once

#include "machgui/GameSetup.hpp"
#include "machgui/GameType.hpp"

#include "machphys/machphys.hpp"

#include <string>

class MachGuiDbSavedGame;
class MachGuiDispositionChangeNotifiable;
class MachGuiMessageBroker;

class MachInGameScreen;
class MachLogGameCreationData;
class RenCursor2d;
class W4dSceneManager;

namespace MachGui
{

class ProgressIndicator;
class MultiplayerSession;

class GameLauncher
{
public:
    GameLauncher(
        W4dSceneManager& sceneManager,
        MachInGameScreen& inGameScreen,
        MachGuiDispositionChangeNotifiable& dispositionNotifiable,
        MachGuiMessageBroker& messageBroker,
        RenCursor2d* pMenuCursor,
        GameType& gameType);

    void startCampaign(ProgressIndicator& progress, const CampaignLaunch& launch);
    void startSkirmish(ProgressIndicator& progress, const SkirmishLaunch& launch);
    void startMultiplayer(ProgressIndicator& progress, const MultiplayerLaunch& launch, MultiplayerSession& session);
    void startBarePlanet(ProgressIndicator& progress, const std::string& planet, MachPhys::Race race);

    void loadSavedGame(MachGuiDbSavedGame& savedGame, ProgressIndicator& progress);
    void unloadGame();

private:
    static void setVictoryCondition(MachLogGameCreationData& gameData, VictoryCondition condition);

    W4dSceneManager& sceneManager_;
    MachInGameScreen& inGameScreen_;
    MachGuiDispositionChangeNotifiable& dispositionNotifiable_;
    MachGuiMessageBroker& messageBroker_;
    RenCursor2d* pMenuCursor_{};
    GameType& gameType_;
};

} // namespace MachGui
