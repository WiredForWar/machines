#include "machgui/MenuTransitions.hpp"

#include <gtest/gtest.h>

using namespace MachGui;
using enum MachGuiStartupScreens::Context;

TEST(MenuTransitionsTests, LeavingMultiplayerOptionsReturnsToJoin)
{
    const std::optional<MenuTransitions::Transition> transition =
        MenuTransitions::forButton(CTX_MPINGAMEOPTIONS, ButtonEvent::EXIT);
    ASSERT_TRUE(transition);
    EXPECT_EQ(transition->destination, CTX_JOIN);
}

TEST(MenuTransitionsTests, EscapeFromMainMenuRequestsQuitConfirmation)
{
    const std::optional<MenuTransitions::KeyTransition> transition =
        MenuTransitions::forKey(CTX_MAINMENU, Device::KeyCode::ESCAPE);
    ASSERT_TRUE(transition);
    EXPECT_EQ(transition->transition.destination, CTX_MAINMENU);
    EXPECT_FALSE(transition->transition.animate);
    EXPECT_EQ(transition->buttonEvent, ButtonEvent::DUMMY_OK);
}

TEST(MenuTransitionsTests, SkippingAnAnimationDoesNotSimulateAButton)
{
    const std::optional<MenuTransitions::KeyTransition> transition =
        MenuTransitions::forKey(CTX_TRANSITION, Device::KeyCode::SPACE);
    ASSERT_TRUE(transition);
    EXPECT_EQ(transition->transition.destination, CTX_TRANSITIONEND);
    EXPECT_FALSE(transition->buttonEvent);
}

TEST(MenuTransitionsTests, SkippingTheIntroKeepsTheMainMenuOpen)
{
    EXPECT_EQ(MenuTransitions::afterTimeout(CTX_LOADINGEXE, 0, false, true), CTX_MAINMENU);
    EXPECT_FALSE(MenuTransitions::afterTimeout(CTX_MAINMENU, 301, false, true));
    EXPECT_EQ(MenuTransitions::afterTimeout(CTX_MAINMENU, 301, false, false), CTX_PROBEACCLAIMLOGO);
}

TEST(MenuTransitionsTests, TimedAndAnimatedScreensWaitForTheirOwnConditions)
{
    EXPECT_FALSE(MenuTransitions::afterTimeout(CTX_LEGALSCREEN, 5, true, false));
    EXPECT_EQ(MenuTransitions::afterTimeout(CTX_LEGALSCREEN, 5.1, true, false), CTX_PROBEACCLAIMLOGO);
    EXPECT_FALSE(MenuTransitions::afterTimeout(CTX_TRANSITION, 10, false, false));
    EXPECT_EQ(MenuTransitions::afterTimeout(CTX_TRANSITION, 0, true, false), CTX_TRANSITIONEND);
}
