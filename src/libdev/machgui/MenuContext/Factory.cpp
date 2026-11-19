#include "machgui/MenuContext/Factory.hpp"

#include "machgui/MenuContext/CtxBriefing.hpp"
#include "machgui/MenuContext/CtxCampaign.hpp"
#include "machgui/MenuContext/CtxDeBriefing.hpp"
#include "machgui/MenuContext/CtxHotKeys.hpp"
#include "machgui/MenuContext/CtxImReady.hpp"
#include "machgui/MenuContext/CtxInGameOptions.hpp"
#include "machgui/MenuContext/CtxJoin.hpp"
#include "machgui/MenuContext/CtxLoad.hpp"
#include "machgui/MenuContext/CtxMainMenu.hpp"
#include "machgui/MenuContext/CtxMultiplayer.hpp"
#include "machgui/MenuContext/CtxOptions.hpp"
#include "machgui/MenuContext/CtxSave.hpp"
#include "machgui/MenuContext/CtxScenario.hpp"
#include "machgui/MenuContext/CtxSettings.hpp"
#include "machgui/MenuContext/CtxSinglePlayer.hpp"
#include "machgui/MenuContext/CtxSkirmish.hpp"
#include "machgui/MenuContext/CtxStatistics.hpp"
#include "machgui/StartupScreens.hpp"

namespace MachGui
{

std::unique_ptr<GameMenuContext> makeMenuContext(MachGuiStartupScreens& screens, MenuScreen context)
{
    using enum MenuScreen;

    switch (context)
    {
        case CTX_MAINMENU:
            return std::make_unique<MachGuiCtxMainMenu>(
                &screens,
                screens,
                screens.dialogs());
        case CTX_SINGLEPLAYER:
            return std::make_unique<MachGuiCtxSinglePlayer>(&screens, screens);
        case CTX_JOIN:
            return std::make_unique<MachGuiCtxJoin>(
                &screens,
                screens,
                screens.dialogs(),
                screens.popups(),
                *screens.lobbySetup());
        case CTX_IMREADY:
            return std::make_unique<MachGuiCtxImReady>(
                &screens,
                screens,
                *screens.lobbySetup(),
                screens.messageBroker(),
                screens.dialogs(),
                screens.popups(),
                [&screens] { screens.contextFinishFromLobby(); },
                [&screens] { return screens.ignoreHostLostSystemMessage(); });
        case CTX_CAMPAIGN:
            return std::make_unique<MachGuiCtxCampaign>(
                &screens,
                screens,
                screens.dialogs());
        case CTX_MULTIPLAYER:
            return std::make_unique<MachGuiCtxMultiplayer>(
                &screens,
                screens,
                screens.dialogs(),
                *screens.lobbySetup());
        case CTX_HOTKEYS:
            return std::make_unique<MachGuiCtxHotKeys>(
                &screens,
                screens,
                screens.menuAnimations());
        case CTX_SAVE:
            return std::make_unique<MachGuiCtxSave>(
                &screens,
                screens,
                screens.dialogs(),
                screens.inGameScreen(),
                screens.gameType());
        case CTX_LOAD:
        case CTX_IGLOAD:
            return std::make_unique<MachGuiCtxLoad>(
                &screens,
                screens,
                screens.dialogs(),
                [&screens](MachGuiDbSavedGame& savedGame) {
                    screens.unloadGame();
                    screens.loadSavedGame(&savedGame);
                });
        case CTX_BRIEFING:
        case CTX_IGBRIEFING:
            return std::make_unique<MachGuiCtxBriefing>(
                &screens,
                screens,
                screens.menuAnimations());
        case CTX_CADEBRIEFING:
        case CTX_MPDEBRIEFING:
        case CTX_SKDEBRIEFING:
            return std::make_unique<MachGuiCtxDeBriefing>(
                &screens,
                screens,
                screens.menuAnimations(),
                screens.inGameScreen(),
                screens.gameType(),
                GameMenuActions{
                    .unload = [&screens] { screens.unloadGame(); },
                    .restart = [&screens] { screens.restartGame(); },
                },
                [&screens] { screens.contextFinishFromLobby(); });
        case CTX_CASTATISTICS:
        case CTX_MPSTATISTICS:
        case CTX_SKSTATISTICS:
            return std::make_unique<MachGuiCtxStatistics>(
                &screens,
                screens,
                screens.menuAnimations(),
                screens.multiplayerSession());
        case CTX_SCENARIO:
            return std::make_unique<MachGuiCtxScenario>(
                &screens,
                screens,
                screens.menuAnimations(),
                [&screens](MachGuiDbScenario& scenario) { screens.selectCampaignScenario(scenario); });
        case CTX_SKIRMISH:
            return std::make_unique<MachGuiCtxSkirmish>(
                &screens,
                screens,
                screens.popups(),
                [&screens](const SkirmishLaunch& setup) { screens.setSkirmishSetup(setup); });
        case CTX_SETTINGS:
            return std::make_unique<MachGuiCtxSettings>(
                &screens,
                screens,
                screens.popups(),
                *screens.lobbySetup());
        case CTX_INGAMEOP:
            return std::make_unique<MachGuiCtxInGameOptions>(
                &screens,
                screens,
                screens.dialogs(),
                screens.gameType(),
                GameMenuActions{
                    .unload = [&screens] { screens.unloadGame(); },
                    .restart = [&screens] { screens.restartGame(); },
                });
        case CTX_OPTIONS:
        case CTX_IGOPTIONS:
            return std::make_unique<MachGuiCtxOptions>(
                &screens,
                screens,
                screens.dialogs(),
                screens.popups());
        default:
            return {};
    }
}

} // namespace MachGui
