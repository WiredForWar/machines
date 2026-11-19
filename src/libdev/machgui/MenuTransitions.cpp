#include "machgui/MenuTransitions.hpp"

#include <algorithm>
#include <span>

namespace MachGui::MenuTransitions
{
namespace
{

using Context = MachGuiStartupScreens::Context;
using enum MachGuiStartupScreens::Context;

#ifdef DEMO
constexpr bool cDemoVersion{true};
#else
constexpr bool cDemoVersion{false};
#endif

struct ButtonRule
{
    Context source{};
    ButtonEvent buttonEvent{};
    Context destination{};
    bool animate{};
};

struct TimeoutRule
{
    enum Type
    {
        TIMEOUT,
        FLIC_FINISHED
    };

    Context source{};
    Context destination{};
    Type type{};
    double seconds{};
};

struct KeyRule
{
    Context source{};
    Device::KeyCode key{};
    Context destination{};
    bool animate{};
    ButtonEvent buttonEvent{};
};

std::span<const ButtonRule> buttonRules()
{
    if constexpr (cDemoVersion)
    {
        static constexpr ButtonRule csi[] = {
            { CTX_MULTIPLAYER, ButtonEvent::JOIN, CTX_JOIN, false },
            { CTX_MULTIPLAYER, ButtonEvent::EXIT, CTX_MAINMENU, false },
            { CTX_JOIN, ButtonEvent::EXIT, CTX_MULTIPLAYER, false },
            { CTX_JOIN, ButtonEvent::CREATE, CTX_IMREADY, false },
            { CTX_JOIN, ButtonEvent::JOIN, CTX_IMREADY, false },
            { CTX_IMREADY, ButtonEvent::EXIT, CTX_JOIN, false },
            { CTX_IMREADY, ButtonEvent::SETTINGS, CTX_SETTINGS, false },
            { CTX_SETTINGS, ButtonEvent::EXIT, CTX_IMREADY, false },
            { CTX_SETTINGS, ButtonEvent::OK, CTX_IMREADY, false },
            { CTX_MAINMENU, ButtonEvent::EXIT, CTX_SPLASH1, false },
            { CTX_MAINMENU, ButtonEvent::DUMMY_OK, CTX_SPLASH1, false },
            { CTX_MAINMENU, ButtonEvent::CAMPAIGN, CTX_SCENARIO, false },
            { CTX_MAINMENU, ButtonEvent::SKIRMISH, CTX_SKIRMISH, false },
            { CTX_MAINMENU, ButtonEvent::OPTIONS, CTX_OPTIONS, false },
            { CTX_MAINMENU, ButtonEvent::MULTIPLAYER, CTX_MULTIPLAYER, false },
            { CTX_SCENARIO, ButtonEvent::EXIT, CTX_MAINMENU, false },
            { CTX_SCENARIO, ButtonEvent::OK, CTX_BRIEFING, false },
            { CTX_BRIEFING, ButtonEvent::EXIT, CTX_SCENARIO, false },
            { CTX_BRIEFING, ButtonEvent::STARTGAME, CTX_GAME, false },
            { CTX_IGBRIEFING, ButtonEvent::EXIT, CTX_INGAMEOP, false },
            { CTX_IGBRIEFING, ButtonEvent::STARTGAME, CTX_BACKTOGAME, false },
            { CTX_SKIRMISH, ButtonEvent::EXIT, CTX_MAINMENU, false },
            { CTX_SKIRMISH, ButtonEvent::OK, CTX_SKIRMISH_GAME, false },

            { CTX_OPTIONS, ButtonEvent::OK, CTX_MAINMENU, false },
            { CTX_OPTIONS, ButtonEvent::EXIT, CTX_MAINMENU, false },

            { CTX_CAINGAMEOPTIONS, ButtonEvent::EXIT, CTX_SCENARIO, false },
            { CTX_CAINGAMEOPTIONS, ButtonEvent::CONTINUE, CTX_BACKTOGAME, false },
            { CTX_CAINGAMEOPTIONS, ButtonEvent::OPTIONS, CTX_IGOPTIONS, false },
            { CTX_CAINGAMEOPTIONS, ButtonEvent::BRIEFING, CTX_IGBRIEFING, false },

            { CTX_SKINGAMEOPTIONS, ButtonEvent::EXIT, CTX_SKIRMISH, false },
            { CTX_SKINGAMEOPTIONS, ButtonEvent::CONTINUE, CTX_BACKTOGAME, false },
            { CTX_SKINGAMEOPTIONS, ButtonEvent::OPTIONS, CTX_IGOPTIONS, false },
            { CTX_SKINGAMEOPTIONS, ButtonEvent::BRIEFING, CTX_IGBRIEFING, false },

            { CTX_MPINGAMEOPTIONS, ButtonEvent::EXIT, CTX_JOIN, false },
            { CTX_MPINGAMEOPTIONS, ButtonEvent::CONTINUE, CTX_BACKTOGAME, false },
            { CTX_MPINGAMEOPTIONS, ButtonEvent::OPTIONS, CTX_IGOPTIONS, false },
            { CTX_MPINGAMEOPTIONS, ButtonEvent::BRIEFING, CTX_IGBRIEFING, false },

            { CTX_CAINGAMEOPTIONS, ButtonEvent::EXIT, CTX_MAINMENU, false },
            { CTX_CAINGAMEOPTIONS, ButtonEvent::CONTINUE, CTX_BACKTOGAME, false },
            { CTX_CAINGAMEOPTIONS, ButtonEvent::BRIEFING, CTX_IGBRIEFING, false },
            { CTX_SKINGAMEOPTIONS, ButtonEvent::EXIT, CTX_MAINMENU, false },
            { CTX_SKINGAMEOPTIONS, ButtonEvent::CONTINUE, CTX_BACKTOGAME, false },
            { CTX_SKINGAMEOPTIONS, ButtonEvent::BRIEFING, CTX_IGBRIEFING, false },

            { CTX_MPINGAMEOPTIONS, ButtonEvent::EXIT, CTX_MAINMENU, false },
            { CTX_MPINGAMEOPTIONS, ButtonEvent::CONTINUE, CTX_BACKTOGAME, false },
            { CTX_MPINGAMEOPTIONS, ButtonEvent::BRIEFING, CTX_IGBRIEFING, false },

            { CTX_IGOPTIONS, ButtonEvent::OK, CTX_INGAMEOP, false },
            { CTX_IGOPTIONS, ButtonEvent::EXIT, CTX_INGAMEOP, false },
            { CTX_CADEBRIEFING, ButtonEvent::CONTINUE, CTX_SCENARIO, false },
            { CTX_SKDEBRIEFING, ButtonEvent::CONTINUE, CTX_SKIRMISH, false },
            { CTX_MPDEBRIEFING, ButtonEvent::CONTINUE, CTX_JOIN, false },
        };

        return csi;
    }
    else
    {
        static constexpr ButtonRule csi[] = {
            { CTX_SINGLEPLAYER, ButtonEvent::EXIT, CTX_MAINMENU, true },
            { CTX_SINGLEPLAYER, ButtonEvent::CAMPAIGN, CTX_CAMPAIGN, true },
            { CTX_SINGLEPLAYER, ButtonEvent::SKIRMISH, CTX_SKIRMISH, true },
            { CTX_SINGLEPLAYER, ButtonEvent::LOADGAME, CTX_LOAD, true },
            { CTX_MULTIPLAYER, ButtonEvent::JOIN, CTX_JOIN, true },
            { CTX_MULTIPLAYER, ButtonEvent::EXIT, CTX_MAINMENU, true },
            { CTX_JOIN, ButtonEvent::EXIT, CTX_MULTIPLAYER, true },
            { CTX_JOIN, ButtonEvent::CREATE, CTX_IMREADY, true },
            { CTX_JOIN, ButtonEvent::JOIN, CTX_IMREADY, true },
            { CTX_IMREADY, ButtonEvent::EXIT, CTX_JOIN, true },
            { CTX_IMREADY, ButtonEvent::SETTINGS, CTX_SETTINGS, true },
            { CTX_SETTINGS, ButtonEvent::EXIT, CTX_IMREADY, true },
            { CTX_SETTINGS, ButtonEvent::OK, CTX_IMREADY, true },
            { CTX_MAINMENU, ButtonEvent::EXIT, CTX_FINISH, true },
            { CTX_MAINMENU, ButtonEvent::DUMMY_OK, CTX_FINISH, true },
            { CTX_MAINMENU, ButtonEvent::SINGLEPLAYER, CTX_SINGLEPLAYER, true },
            { CTX_MAINMENU, ButtonEvent::OPTIONS, CTX_OPTIONS, true },
            { CTX_MAINMENU, ButtonEvent::MULTIPLAYER, CTX_MULTIPLAYER, true },
            { CTX_CAMPAIGN, ButtonEvent::EXIT, CTX_SINGLEPLAYER, true },
            { CTX_CAMPAIGN, ButtonEvent::OK, CTX_SCENARIO, true },
            { CTX_SCENARIO, ButtonEvent::EXIT, CTX_CAMPAIGN, true },
            { CTX_SCENARIO, ButtonEvent::OK, CTX_BRIEFING, true },
            { CTX_BRIEFING, ButtonEvent::EXIT, CTX_SCENARIO, true },
            { CTX_BRIEFING, ButtonEvent::STARTGAME, CTX_ENTRYFLIC, false },
            { CTX_IGBRIEFING, ButtonEvent::EXIT, CTX_INGAMEOP, true },
            { CTX_IGBRIEFING, ButtonEvent::STARTGAME, CTX_BACKTOGAME, false },
            { CTX_SKIRMISH, ButtonEvent::EXIT, CTX_SINGLEPLAYER, true },
            { CTX_SKIRMISH, ButtonEvent::OK, CTX_SKIRMISH_GAME, false },

            { CTX_CAINGAMEOPTIONS, ButtonEvent::EXIT, CTX_SCENARIO, true },
            { CTX_CAINGAMEOPTIONS, ButtonEvent::CONTINUE, CTX_BACKTOGAME, false },
            { CTX_CAINGAMEOPTIONS, ButtonEvent::OPTIONS, CTX_IGOPTIONS, true },
            { CTX_CAINGAMEOPTIONS, ButtonEvent::LOADGAME, CTX_IGLOAD, true },
            { CTX_CAINGAMEOPTIONS, ButtonEvent::SAVEGAME, CTX_SAVE, true },
            { CTX_CAINGAMEOPTIONS, ButtonEvent::BRIEFING, CTX_IGBRIEFING, true },
            { CTX_CAINGAMEOPTIONS, ButtonEvent::HOTKEYS, CTX_HOTKEYS, true },

            { CTX_SKINGAMEOPTIONS, ButtonEvent::EXIT, CTX_SKIRMISH, true },
            { CTX_SKINGAMEOPTIONS, ButtonEvent::CONTINUE, CTX_BACKTOGAME, false },
            { CTX_SKINGAMEOPTIONS, ButtonEvent::OPTIONS, CTX_IGOPTIONS, true },
            { CTX_SKINGAMEOPTIONS, ButtonEvent::LOADGAME, CTX_IGLOAD, true },
            { CTX_SKINGAMEOPTIONS, ButtonEvent::SAVEGAME, CTX_SAVE, true },
            { CTX_SKINGAMEOPTIONS, ButtonEvent::BRIEFING, CTX_IGBRIEFING, true },
            { CTX_SKINGAMEOPTIONS, ButtonEvent::HOTKEYS, CTX_HOTKEYS, true },

            { CTX_MPINGAMEOPTIONS, ButtonEvent::EXIT, CTX_JOIN, true },
            { CTX_MPINGAMEOPTIONS, ButtonEvent::CONTINUE, CTX_BACKTOGAME, false },
            { CTX_MPINGAMEOPTIONS, ButtonEvent::OPTIONS, CTX_IGOPTIONS, true },
            { CTX_MPINGAMEOPTIONS, ButtonEvent::LOADGAME, CTX_IGLOAD, true },
            { CTX_MPINGAMEOPTIONS, ButtonEvent::SAVEGAME, CTX_SAVE, true },
            { CTX_MPINGAMEOPTIONS, ButtonEvent::BRIEFING, CTX_IGBRIEFING, true },
            { CTX_MPINGAMEOPTIONS, ButtonEvent::HOTKEYS, CTX_HOTKEYS, true },

            { CTX_OPTIONS, ButtonEvent::OK, CTX_MAINMENU, true },
            { CTX_OPTIONS, ButtonEvent::EXIT, CTX_MAINMENU, true },
            { CTX_IGOPTIONS, ButtonEvent::OK, CTX_INGAMEOP, true },
            { CTX_IGOPTIONS, ButtonEvent::EXIT, CTX_INGAMEOP, true },
            { CTX_HOTKEYS, ButtonEvent::EXIT, CTX_INGAMEOP, true },
            { CTX_LOAD, ButtonEvent::EXIT, CTX_SINGLEPLAYER, true },
            { CTX_LOAD, ButtonEvent::OK, CTX_BACKTOGAME, false },
            { CTX_IGLOAD, ButtonEvent::EXIT, CTX_INGAMEOP, true },
            { CTX_IGLOAD, ButtonEvent::OK, CTX_BACKTOGAME, false },
            { CTX_SAVE, ButtonEvent::EXIT, CTX_INGAMEOP, true },
            { CTX_SAVE, ButtonEvent::OK, CTX_INGAMEOP, true },
            { CTX_CADEBRIEFING, ButtonEvent::CONTINUE, CTX_SCENARIO, true },
            { CTX_SKDEBRIEFING, ButtonEvent::CONTINUE, CTX_SKIRMISH, true },
            { CTX_MPDEBRIEFING, ButtonEvent::CONTINUE, CTX_JOIN, true },
            { CTX_CADEBRIEFING, ButtonEvent::STATISTICS, CTX_CASTATISTICS, true },
            { CTX_SKDEBRIEFING, ButtonEvent::STATISTICS, CTX_SKSTATISTICS, true },
            { CTX_MPDEBRIEFING, ButtonEvent::STATISTICS, CTX_MPSTATISTICS, true },
            { CTX_CASTATISTICS, ButtonEvent::EXIT, CTX_CADEBRIEFING, true },
            { CTX_SKSTATISTICS, ButtonEvent::EXIT, CTX_SKDEBRIEFING, true },
            { CTX_MPSTATISTICS, ButtonEvent::EXIT, CTX_MPDEBRIEFING, true },
        };

        return csi;
    }
}

std::span<const TimeoutRule> timeoutRules()
{
    if constexpr (cDemoVersion)
    {
        static constexpr TimeoutRule cti[] = {
            { CTX_LEGALSCREEN, CTX_PROBEACCLAIMLOGO, TimeoutRule::TIMEOUT, 5 },
            { CTX_PROBEACCLAIMLOGO, CTX_INTROANIMATION, TimeoutRule::TIMEOUT, 5 },
            { CTX_INTROANIMATION, CTX_MAINMENU, TimeoutRule::FLIC_FINISHED, 0 },
            { CTX_MAINMENU, CTX_PROBEACCLAIMLOGO, TimeoutRule::TIMEOUT, 300 },
            { CTX_DEMO, CTX_PROBEACCLAIMLOGO, TimeoutRule::TIMEOUT, 2 },
            { CTX_TRANSITION, CTX_TRANSITIONEND, TimeoutRule::FLIC_FINISHED, 0 },
            { CTX_SPLASH1, CTX_SPLASH2, TimeoutRule::TIMEOUT, 5 },
            { CTX_SPLASH2, CTX_FINISH, TimeoutRule::TIMEOUT, 5 },
            { CTX_LOADINGEXE, CTX_PROBEACCLAIMLOGO, TimeoutRule::TIMEOUT, 0 },
            { CTX_VICTORYFLIC, CTX_DEBRIEFING, TimeoutRule::FLIC_FINISHED, 0 },
            { CTX_DEFEATFLIC, CTX_DEBRIEFING, TimeoutRule::FLIC_FINISHED, 0 },
        };

        return cti;
    }
    else
    {
        static constexpr TimeoutRule cti[] = {
            { CTX_LEGALSCREEN, CTX_PROBEACCLAIMLOGO, TimeoutRule::TIMEOUT, 5 },
            { CTX_PROBEACCLAIMLOGO, CTX_CHARYBDISLOGO, TimeoutRule::TIMEOUT, 5 },
            { CTX_CHARYBDISLOGO, CTX_INTROANIMATION, TimeoutRule::TIMEOUT, 5 },
            { CTX_INTROANIMATION, CTX_MAINMENU, TimeoutRule::FLIC_FINISHED, 0 },
            { CTX_MAINMENU, CTX_PROBEACCLAIMLOGO, TimeoutRule::TIMEOUT, 300 },
            { CTX_DEMO, CTX_PROBEACCLAIMLOGO, TimeoutRule::TIMEOUT, 2 },
            { CTX_VICTORY, CTX_DEBRIEFING, TimeoutRule::TIMEOUT, 19 },
            { CTX_DEFEAT, CTX_DEBRIEFING, TimeoutRule::TIMEOUT, 14 },
            { CTX_TRANSITION, CTX_TRANSITIONEND, TimeoutRule::FLIC_FINISHED, 0 },
            { CTX_POSTLOADINGANIMATION, CTX_LEGALSCREEN, TimeoutRule::FLIC_FINISHED, 0 },
            { CTX_LOADINGEXE, CTX_POSTLOADINGANIMATION, TimeoutRule::TIMEOUT, 0 },
            { CTX_VICTORYFLIC, CTX_DEBRIEFING, TimeoutRule::FLIC_FINISHED, 0 },
            { CTX_DEFEATFLIC, CTX_DEBRIEFING, TimeoutRule::FLIC_FINISHED, 0 },
            { CTX_ENTRYFLIC, CTX_GAME, TimeoutRule::FLIC_FINISHED, 0 },
        };

        return cti;
    }
}

std::span<const KeyRule> keyRules()
{
    if constexpr (cDemoVersion)
    {
        static constexpr KeyRule cki[] = {
            { CTX_PROBEACCLAIMLOGO, Device::KeyCode::ESCAPE, CTX_MAINMENU, false, ButtonEvent::NO_IMP },
            { CTX_PROBEACCLAIMLOGO, Device::KeyCode::SPACE, CTX_MAINMENU, false, ButtonEvent::NO_IMP },
            { CTX_LEGALSCREEN, Device::KeyCode::ESCAPE, CTX_PROBEACCLAIMLOGO, false, ButtonEvent::NO_IMP },
            { CTX_LEGALSCREEN, Device::KeyCode::SPACE, CTX_PROBEACCLAIMLOGO, false, ButtonEvent::NO_IMP },
            { CTX_MULTIPLAYER, Device::KeyCode::ENTER, CTX_JOIN, false, ButtonEvent::JOIN },
            { CTX_MULTIPLAYER, Device::KeyCode::ESCAPE, CTX_MAINMENU, false, ButtonEvent::EXIT },
            { CTX_IGOPTIONS, Device::KeyCode::ENTER, CTX_INGAMEOP, false, ButtonEvent::OK },
            { CTX_IGOPTIONS, Device::KeyCode::ESCAPE, CTX_INGAMEOP, false, ButtonEvent::EXIT },
            { CTX_JOIN, Device::KeyCode::ESCAPE, CTX_MULTIPLAYER, false, ButtonEvent::EXIT },
            { CTX_SETTINGS, Device::KeyCode::ESCAPE, CTX_IMREADY, false, ButtonEvent::EXIT },
            { CTX_SETTINGS, Device::KeyCode::ENTER, CTX_IMREADY, false, ButtonEvent::OK },
            { CTX_SKIRMISH, Device::KeyCode::ESCAPE, CTX_MAINMENU, false, ButtonEvent::EXIT },
            { CTX_SKIRMISH, Device::KeyCode::ENTER, CTX_SKIRMISH_GAME, false, ButtonEvent::OK },
            { CTX_SCENARIO, Device::KeyCode::ESCAPE, CTX_MAINMENU, false, ButtonEvent::EXIT },
            { CTX_SCENARIO, Device::KeyCode::ENTER, CTX_BRIEFING, false, ButtonEvent::OK },
            { CTX_BRIEFING, Device::KeyCode::ESCAPE, CTX_SCENARIO, false, ButtonEvent::EXIT },
            { CTX_BRIEFING, Device::KeyCode::ENTER, CTX_GAME, false, ButtonEvent::STARTGAME },
            { CTX_IGBRIEFING, Device::KeyCode::ESCAPE, CTX_INGAMEOP, false, ButtonEvent::EXIT },
            { CTX_IGBRIEFING, Device::KeyCode::ENTER, CTX_BACKTOGAME, false, ButtonEvent::STARTGAME },
            { CTX_IMREADY, Device::KeyCode::ESCAPE, CTX_JOIN, false, ButtonEvent::EXIT },
            { CTX_CADEBRIEFING, Device::KeyCode::ENTER, CTX_SCENARIO, false, ButtonEvent::CONTINUE },
            { CTX_SKDEBRIEFING, Device::KeyCode::ENTER, CTX_SKIRMISH, false, ButtonEvent::CONTINUE },
            { CTX_MPDEBRIEFING, Device::KeyCode::ENTER, CTX_JOIN, false, ButtonEvent::CONTINUE },
            { CTX_CASTATISTICS, Device::KeyCode::ENTER, CTX_CADEBRIEFING, false, ButtonEvent::EXIT },
            { CTX_CASTATISTICS, Device::KeyCode::ESCAPE, CTX_CADEBRIEFING, false, ButtonEvent::EXIT },
            { CTX_SKSTATISTICS, Device::KeyCode::ENTER, CTX_SKDEBRIEFING, false, ButtonEvent::EXIT },
            { CTX_SKSTATISTICS, Device::KeyCode::ESCAPE, CTX_SKDEBRIEFING, false, ButtonEvent::EXIT },
            { CTX_MPSTATISTICS, Device::KeyCode::ENTER, CTX_MPDEBRIEFING, false, ButtonEvent::EXIT },
            { CTX_MPSTATISTICS, Device::KeyCode::ESCAPE, CTX_MPDEBRIEFING, false, ButtonEvent::EXIT },
            { CTX_CAINGAMEOPTIONS, Device::KeyCode::ENTER, CTX_BACKTOGAME, false, ButtonEvent::CONTINUE },
            { CTX_CAINGAMEOPTIONS, Device::KeyCode::ESCAPE, CTX_SCENARIO, false, ButtonEvent::EXIT },
            { CTX_SKINGAMEOPTIONS, Device::KeyCode::ENTER, CTX_BACKTOGAME, false, ButtonEvent::CONTINUE },
            { CTX_SKINGAMEOPTIONS, Device::KeyCode::ESCAPE, CTX_SKIRMISH, false, ButtonEvent::EXIT },
            { CTX_MPINGAMEOPTIONS, Device::KeyCode::ENTER, CTX_BACKTOGAME, false, ButtonEvent::CONTINUE },
            { CTX_MPINGAMEOPTIONS, Device::KeyCode::ESCAPE, CTX_JOIN, false, ButtonEvent::EXIT },
            { CTX_MAINMENU, Device::KeyCode::ESCAPE, CTX_MAINMENU, false, ButtonEvent::DUMMY_OK },
            { CTX_SPLASH1, Device::KeyCode::ESCAPE, CTX_SPLASH2, false, ButtonEvent::EXIT },
            { CTX_SPLASH1, Device::KeyCode::SPACE, CTX_SPLASH2, false, ButtonEvent::EXIT },
            { CTX_SPLASH1, Device::KeyCode::ENTER, CTX_SPLASH2, false, ButtonEvent::EXIT },
            { CTX_SPLASH2, Device::KeyCode::ESCAPE, CTX_FINISH, false, ButtonEvent::EXIT },
            { CTX_SPLASH2, Device::KeyCode::ENTER, CTX_FINISH, false, ButtonEvent::EXIT },
            { CTX_SPLASH2, Device::KeyCode::SPACE, CTX_FINISH, false, ButtonEvent::EXIT },
        };

        return cki;
    }
    else
    {
        static constexpr KeyRule cki[] = {
            { CTX_DEFEAT, Device::KeyCode::ESCAPE, CTX_DEBRIEFING, false, ButtonEvent::NO_IMP },
            { CTX_VICTORY, Device::KeyCode::ESCAPE, CTX_DEBRIEFING, false, ButtonEvent::NO_IMP },
            { CTX_LEGALSCREEN, Device::KeyCode::ESCAPE, CTX_PROBEACCLAIMLOGO, false, ButtonEvent::NO_IMP },
            { CTX_LEGALSCREEN, Device::KeyCode::SPACE, CTX_PROBEACCLAIMLOGO, false, ButtonEvent::NO_IMP },
            { CTX_PROBEACCLAIMLOGO, Device::KeyCode::ESCAPE, CTX_CHARYBDISLOGO, false, ButtonEvent::NO_IMP },
            { CTX_CHARYBDISLOGO, Device::KeyCode::ESCAPE, CTX_INTROANIMATION, false, ButtonEvent::NO_IMP },
            { CTX_DEFEAT, Device::KeyCode::SPACE, CTX_DEBRIEFING, false, ButtonEvent::NO_IMP },
            { CTX_VICTORY, Device::KeyCode::SPACE, CTX_DEBRIEFING, false, ButtonEvent::NO_IMP },
            { CTX_PROBEACCLAIMLOGO, Device::KeyCode::SPACE, CTX_CHARYBDISLOGO, false, ButtonEvent::NO_IMP },
            { CTX_CHARYBDISLOGO, Device::KeyCode::SPACE, CTX_INTROANIMATION, false, ButtonEvent::NO_IMP },
            { CTX_MULTIPLAYER, Device::KeyCode::ENTER, CTX_JOIN, true, ButtonEvent::JOIN },
            { CTX_MULTIPLAYER, Device::KeyCode::ESCAPE, CTX_MAINMENU, true, ButtonEvent::EXIT },
            { CTX_OPTIONS, Device::KeyCode::ENTER, CTX_MAINMENU, true, ButtonEvent::OK },
            { CTX_OPTIONS, Device::KeyCode::ESCAPE, CTX_MAINMENU, true, ButtonEvent::EXIT },
            { CTX_IGOPTIONS, Device::KeyCode::ENTER, CTX_INGAMEOP, true, ButtonEvent::OK },
            { CTX_IGOPTIONS, Device::KeyCode::ESCAPE, CTX_INGAMEOP, true, ButtonEvent::EXIT },
            { CTX_SINGLEPLAYER, Device::KeyCode::ESCAPE, CTX_MAINMENU, true, ButtonEvent::EXIT },
            { CTX_JOIN, Device::KeyCode::ESCAPE, CTX_MULTIPLAYER, true, ButtonEvent::EXIT },
            { CTX_SETTINGS, Device::KeyCode::ESCAPE, CTX_IMREADY, true, ButtonEvent::EXIT },
            { CTX_SETTINGS, Device::KeyCode::ENTER, CTX_IMREADY, true, ButtonEvent::OK },
            { CTX_SKIRMISH, Device::KeyCode::ESCAPE, CTX_SINGLEPLAYER, true, ButtonEvent::EXIT },
            { CTX_SKIRMISH, Device::KeyCode::ENTER, CTX_SKIRMISH_GAME, false, ButtonEvent::OK },
            { CTX_CAMPAIGN, Device::KeyCode::ESCAPE, CTX_SINGLEPLAYER, true, ButtonEvent::EXIT },
            { CTX_CAMPAIGN, Device::KeyCode::ENTER, CTX_SCENARIO, true, ButtonEvent::OK },
            { CTX_SCENARIO, Device::KeyCode::ESCAPE, CTX_CAMPAIGN, true, ButtonEvent::EXIT },
            { CTX_SCENARIO, Device::KeyCode::ENTER, CTX_BRIEFING, true, ButtonEvent::OK },
            { CTX_BRIEFING, Device::KeyCode::ESCAPE, CTX_SCENARIO, true, ButtonEvent::EXIT },
            { CTX_BRIEFING, Device::KeyCode::ENTER, CTX_ENTRYFLIC, false, ButtonEvent::STARTGAME },
            { CTX_IGBRIEFING, Device::KeyCode::ESCAPE, CTX_INGAMEOP, true, ButtonEvent::EXIT },
            { CTX_IGBRIEFING, Device::KeyCode::ENTER, CTX_BACKTOGAME, false, ButtonEvent::STARTGAME },
            { CTX_IMREADY, Device::KeyCode::ESCAPE, CTX_JOIN, true, ButtonEvent::EXIT },
            { CTX_IGLOAD, Device::KeyCode::ESCAPE, CTX_INGAMEOP, true, ButtonEvent::EXIT },
            { CTX_IGLOAD, Device::KeyCode::ENTER, CTX_BACKTOGAME, false, ButtonEvent::OK },
            { CTX_LOAD, Device::KeyCode::ESCAPE, CTX_SINGLEPLAYER, true, ButtonEvent::EXIT },
            { CTX_LOAD, Device::KeyCode::ENTER, CTX_BACKTOGAME, false, ButtonEvent::OK },
            { CTX_SAVE, Device::KeyCode::ESCAPE, CTX_INGAMEOP, true, ButtonEvent::EXIT },
            { CTX_SAVE, Device::KeyCode::ENTER, CTX_INGAMEOP, true, ButtonEvent::OK },
            { CTX_CADEBRIEFING, Device::KeyCode::ENTER, CTX_SCENARIO, true, ButtonEvent::CONTINUE },
            { CTX_SKDEBRIEFING, Device::KeyCode::ENTER, CTX_SKIRMISH, true, ButtonEvent::CONTINUE },
            { CTX_MPDEBRIEFING, Device::KeyCode::ENTER, CTX_JOIN, true, ButtonEvent::CONTINUE },
            { CTX_CASTATISTICS, Device::KeyCode::ENTER, CTX_CADEBRIEFING, true, ButtonEvent::EXIT },
            { CTX_CASTATISTICS, Device::KeyCode::ESCAPE, CTX_CADEBRIEFING, true, ButtonEvent::EXIT },
            { CTX_SKSTATISTICS, Device::KeyCode::ENTER, CTX_SKDEBRIEFING, true, ButtonEvent::EXIT },
            { CTX_SKSTATISTICS, Device::KeyCode::ESCAPE, CTX_SKDEBRIEFING, true, ButtonEvent::EXIT },
            { CTX_MPSTATISTICS, Device::KeyCode::ENTER, CTX_MPDEBRIEFING, true, ButtonEvent::EXIT },
            { CTX_MPSTATISTICS, Device::KeyCode::ESCAPE, CTX_MPDEBRIEFING, true, ButtonEvent::EXIT },
            { CTX_CAINGAMEOPTIONS, Device::KeyCode::ENTER, CTX_BACKTOGAME, false, ButtonEvent::CONTINUE },
            { CTX_SKINGAMEOPTIONS, Device::KeyCode::ENTER, CTX_BACKTOGAME, false, ButtonEvent::CONTINUE },
            { CTX_MPINGAMEOPTIONS, Device::KeyCode::ENTER, CTX_BACKTOGAME, false, ButtonEvent::CONTINUE },
            { CTX_HOTKEYS, Device::KeyCode::ENTER, CTX_INGAMEOP, true, ButtonEvent::EXIT },
            { CTX_HOTKEYS, Device::KeyCode::ESCAPE, CTX_INGAMEOP, true, ButtonEvent::EXIT },
            { CTX_MAINMENU, Device::KeyCode::ESCAPE, CTX_MAINMENU, false, ButtonEvent::DUMMY_OK },
        };

        return cki;
    }
}

bool isIntroScreen(Context context)
{
    switch (context)
    {
        case CTX_POSTLOADINGANIMATION:
        case CTX_LEGALSCREEN:
        case CTX_PROBEACCLAIMLOGO:
        case CTX_CHARYBDISLOGO:
        case CTX_INTROANIMATION:
            return true;
        default:
            break;
    }

    return false;
}

bool isAnimationContext(Context context)
{
    switch (context)
    {
        case CTX_INTROANIMATION:
        case CTX_TRANSITION:
        case CTX_POSTLOADINGANIMATION:
        case CTX_VICTORYFLIC:
        case CTX_DEFEATFLIC:
        case CTX_ENTRYFLIC:
            return true;
        default:
            break;
    }

    return false;
}

} // namespace

std::optional<Transition> forButton(Context context, ButtonEvent event)
{
    const std::span<const ButtonRule> rules = buttonRules();
    const auto rule = std::ranges::find_if(rules, [context, event](const ButtonRule& candidate) {
        return candidate.source == context && candidate.buttonEvent == event;
    });
    if (rule == rules.end())
        return std::nullopt;

    return Transition{ .destination = rule->destination, .animate = rule->animate };
}

std::optional<KeyTransition> forKey(Context context, Device::KeyCode key)
{
    if (isAnimationContext(context) && (key == Device::KeyCode::ESCAPE || key == Device::KeyCode::SPACE))
    {
        const std::span<const TimeoutRule> rules = timeoutRules();
        const auto rule = std::ranges::find(rules, context, &TimeoutRule::source);
        if (rule != rules.end())
            return KeyTransition{ .transition = { .destination = rule->destination } };
    }

    const std::span<const KeyRule> rules = keyRules();
    const auto rule = std::ranges::find_if(rules, [context, key](const KeyRule& candidate) {
        return candidate.source == context && candidate.key == key;
    });
    if (rule == rules.end())
        return std::nullopt;

    return KeyTransition{
        .transition = { .destination = rule->destination, .animate = rule->animate },
        .buttonEvent = rule->buttonEvent,
    };
}

std::optional<Context> afterTimeout(Context context, double elapsed, bool animationFinished, bool skipIntro)
{
    const std::span<const TimeoutRule> rules = timeoutRules();
    const auto rule = std::ranges::find(rules, context, &TimeoutRule::source);
    if (rule == rules.end())
        return std::nullopt;

    if (skipIntro && isIntroScreen(rule->destination))
    {
        if (context == CTX_MAINMENU)
            return std::nullopt;

        return CTX_MAINMENU;
    }

    if (rule->type == TimeoutRule::TIMEOUT ? elapsed > rule->seconds : animationFinished)
        return rule->destination;

    return std::nullopt;
}

} // namespace MachGui::MenuTransitions
