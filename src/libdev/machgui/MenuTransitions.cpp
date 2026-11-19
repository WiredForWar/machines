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
    bool playClick{};
};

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
            { CTX_PROBEACCLAIMLOGO, Device::KeyCode::ESCAPE, CTX_MAINMENU, false },
            { CTX_PROBEACCLAIMLOGO, Device::KeyCode::SPACE, CTX_MAINMENU, false },
            { CTX_LEGALSCREEN, Device::KeyCode::ESCAPE, CTX_PROBEACCLAIMLOGO, false },
            { CTX_LEGALSCREEN, Device::KeyCode::SPACE, CTX_PROBEACCLAIMLOGO, false },

            { CTX_SPLASH1, Device::KeyCode::ESCAPE, CTX_SPLASH2, true },
            { CTX_SPLASH1, Device::KeyCode::SPACE, CTX_SPLASH2, true },
            { CTX_SPLASH1, Device::KeyCode::ENTER, CTX_SPLASH2, true },
            { CTX_SPLASH2, Device::KeyCode::ESCAPE, CTX_FINISH, true },
            { CTX_SPLASH2, Device::KeyCode::ENTER, CTX_FINISH, true },
            { CTX_SPLASH2, Device::KeyCode::SPACE, CTX_FINISH, true },
        };

        return cki;
    }
    else
    {
        static constexpr KeyRule cki[] = {
            { CTX_DEFEAT, Device::KeyCode::ESCAPE, CTX_DEBRIEFING, false },
            { CTX_VICTORY, Device::KeyCode::ESCAPE, CTX_DEBRIEFING, false },
            { CTX_LEGALSCREEN, Device::KeyCode::ESCAPE, CTX_PROBEACCLAIMLOGO, false },
            { CTX_LEGALSCREEN, Device::KeyCode::SPACE, CTX_PROBEACCLAIMLOGO, false },
            { CTX_PROBEACCLAIMLOGO, Device::KeyCode::ESCAPE, CTX_CHARYBDISLOGO, false },
            { CTX_CHARYBDISLOGO, Device::KeyCode::ESCAPE, CTX_INTROANIMATION, false },
            { CTX_DEFEAT, Device::KeyCode::SPACE, CTX_DEBRIEFING, false },
            { CTX_VICTORY, Device::KeyCode::SPACE, CTX_DEBRIEFING, false },
            { CTX_PROBEACCLAIMLOGO, Device::KeyCode::SPACE, CTX_CHARYBDISLOGO, false },
            { CTX_CHARYBDISLOGO, Device::KeyCode::SPACE, CTX_INTROANIMATION, false },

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

std::optional<KeyTransition> forKey(Context context, Device::KeyCode key)
{
    if (isAnimationContext(context) && (key == Device::KeyCode::ESCAPE || key == Device::KeyCode::SPACE))
    {
        const std::span<const TimeoutRule> rules = timeoutRules();
        const auto rule = std::ranges::find(rules, context, &TimeoutRule::source);
        if (rule != rules.end())
            return KeyTransition{ .destination = rule->destination };
    }

    const std::span<const KeyRule> rules = keyRules();
    const auto rule = std::ranges::find_if(rules, [context, key](const KeyRule& candidate) {
        return candidate.source == context && candidate.key == key;
    });
    if (rule == rules.end())
        return std::nullopt;

    return KeyTransition{
        .destination = rule->destination,
        .playClick = rule->playClick,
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
