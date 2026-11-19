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

namespace MachGui
{

std::unique_ptr<GameMenuContext> makeMenuContext(MachGuiStartupScreens& screens, MachGuiStartupScreens::Context context)
{
    using enum MachGuiStartupScreens::Context;

    switch (context)
    {
        case CTX_MAINMENU:
            return std::make_unique<MachGuiCtxMainMenu>(&screens);
        case CTX_SINGLEPLAYER:
            return std::make_unique<MachGuiCtxSinglePlayer>(&screens);
        case CTX_JOIN:
            return std::make_unique<MachGuiCtxJoin>(&screens);
        case CTX_IMREADY:
            return std::make_unique<MachGuiCtxImReady>(&screens);
        case CTX_CAMPAIGN:
            return std::make_unique<MachGuiCtxCampaign>(&screens);
        case CTX_MULTIPLAYER:
            return std::make_unique<MachGuiCtxMultiplayer>(&screens);
        case CTX_HOTKEYS:
            return std::make_unique<MachGuiCtxHotKeys>(&screens);
        case CTX_SAVE:
            return std::make_unique<MachGuiCtxSave>(&screens);
        case CTX_LOAD:
        case CTX_IGLOAD:
            return std::make_unique<MachGuiCtxLoad>(&screens);
        case CTX_BRIEFING:
        case CTX_IGBRIEFING:
            return std::make_unique<MachGuiCtxBriefing>(&screens);
        case CTX_CADEBRIEFING:
        case CTX_MPDEBRIEFING:
        case CTX_SKDEBRIEFING:
            return std::make_unique<MachGuiCtxDeBriefing>(&screens);
        case CTX_CASTATISTICS:
        case CTX_MPSTATISTICS:
        case CTX_SKSTATISTICS:
            return std::make_unique<MachGuiCtxStatistics>(&screens);
        case CTX_SCENARIO:
            return std::make_unique<MachGuiCtxScenario>(&screens);
        case CTX_SKIRMISH:
            return std::make_unique<MachGuiCtxSkirmish>(&screens);
        case CTX_SETTINGS:
            return std::make_unique<MachGuiCtxSettings>(&screens);
        case CTX_INGAMEOP:
            return std::make_unique<MachGuiCtxInGameOptions>(&screens);
        case CTX_OPTIONS:
        case CTX_IGOPTIONS:
            return std::make_unique<MachGuiCtxOptions>(&screens);
        default:
            return {};
    }
}

} // namespace MachGui
