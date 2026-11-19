#pragma once

#include "machgui/StartupScreens.hpp"

#include <string>

class MachLogGameCreationData;

namespace MachGui
{

class ProgressIndicator;

class GameLauncher
{
public:
    GameLauncher(
        W4dSceneManager& sceneManager,
        MachInGameScreen& inGameScreen,
        MachGuiStartupData& startupData,
        MachGuiDispositionChangeNotifiable& dispositionNotifiable,
        MachGuiMessageBroker& messageBroker,
        RenCursor2d* pMenuCursor,
        MachGuiStartupScreens::GameType& gameType);

    void startCampaign(ProgressIndicator& progress);
    void startSkirmish(ProgressIndicator& progress);
    void startMultiplayer(ProgressIndicator& progress);
    void startBarePlanet(ProgressIndicator& progress, const std::string& planet, MachPhys::Race race);

    void loadSavedGame(MachGuiDbSavedGame& savedGame, ProgressIndicator& progress);
    void unloadGame();

private:
    void setVictoryCondition(MachLogGameCreationData& gameData);

    W4dSceneManager& sceneManager_;
    MachInGameScreen& inGameScreen_;
    MachGuiStartupData& startupData_;
    MachGuiDispositionChangeNotifiable& dispositionNotifiable_;
    MachGuiMessageBroker& messageBroker_;
    RenCursor2d* pMenuCursor_{};
    MachGuiStartupScreens::GameType& gameType_;
};

} // namespace MachGui
