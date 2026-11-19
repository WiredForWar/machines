#include "machgui/MenuTransitions.hpp"

#include <algorithm>
#include <span>

namespace MachGui::MenuTransitions
{
namespace
{

using Context = MenuScreen;
using enum MenuScreen;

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

        };

        return csi;
    }
    else
    {
        static constexpr ButtonRule csi[] = {
            { CTX_MULTIPLAYER, ButtonEvent::JOIN, CTX_JOIN, true },
            { CTX_MULTIPLAYER, ButtonEvent::EXIT, CTX_MAINMENU, true },
            { CTX_JOIN, ButtonEvent::EXIT, CTX_MULTIPLAYER, true },
            { CTX_JOIN, ButtonEvent::CREATE, CTX_IMREADY, true },
            { CTX_JOIN, ButtonEvent::JOIN, CTX_IMREADY, true },
            { CTX_IMREADY, ButtonEvent::EXIT, CTX_JOIN, true },
            { CTX_IMREADY, ButtonEvent::SETTINGS, CTX_SETTINGS, true },
            { CTX_SETTINGS, ButtonEvent::EXIT, CTX_IMREADY, true },
            { CTX_SETTINGS, ButtonEvent::OK, CTX_IMREADY, true },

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

            { CTX_JOIN, Device::KeyCode::ESCAPE, CTX_MULTIPLAYER, false, ButtonEvent::EXIT },
            { CTX_SETTINGS, Device::KeyCode::ESCAPE, CTX_IMREADY, false, ButtonEvent::EXIT },
            { CTX_SETTINGS, Device::KeyCode::ENTER, CTX_IMREADY, false, ButtonEvent::OK },

            { CTX_IMREADY, Device::KeyCode::ESCAPE, CTX_JOIN, false, ButtonEvent::EXIT },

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

            { CTX_JOIN, Device::KeyCode::ESCAPE, CTX_MULTIPLAYER, true, ButtonEvent::EXIT },
            { CTX_SETTINGS, Device::KeyCode::ESCAPE, CTX_IMREADY, true, ButtonEvent::EXIT },
            { CTX_SETTINGS, Device::KeyCode::ENTER, CTX_IMREADY, true, ButtonEvent::OK },

            { CTX_IMREADY, Device::KeyCode::ESCAPE, CTX_JOIN, true, ButtonEvent::EXIT },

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
