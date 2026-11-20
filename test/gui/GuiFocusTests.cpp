#include <gtest/gtest.h>

#include "TestDisplayable.hpp"

#include "gui/Manager.hpp"

#include <functional>

//////////////////////////////////////////////////////////////////////////////

namespace
{

// A displayable with a reason of its own to decline the keys, standing in for a
// list box with nothing in it.
class PickyDisplayable : public GuiTest::Displayable
{
public:
    PickyDisplayable(GuiDisplayable* pParent, const Gui::Box& box)
        : GuiTest::Displayable(pParent, box)
    {
    }

    void setHasSomethingToDo(bool value) { hasSomethingToDo_ = value; }

    bool isFocusEnabled() const override
    {
        return GuiDisplayable::isFocusEnabled() && hasSomethingToDo_;
    }

private:
    bool hasSomethingToDo_{ true };
};

class InputControl : public GuiTest::Displayable
{
public:
    explicit InputControl(GuiDisplayable* parent)
        : GuiTest::Displayable(parent, Gui::Box(0, 0, 10, 10))
    {
    }

    std::function<void()> onExecute{};
    bool consumesActivation{};
    int activations{};
    int keys{};
    char character{};

    bool executeControl() override
    {
        ++activations;
        if (const std::function<void()> action = onExecute)
        {
            action();
            return true;
        }
        return consumesActivation;
    }

    bool doHandleKeyEvent(const GuiKeyEvent& event) override
    {
        ++keys;
        return true;
    }

    bool doHandleCharEvent(const GuiCharEvent& event) override
    {
        character = event.getChar();
        return true;
    }
};

class InputRoot : public GuiTest::Root
{
public:
    InputRoot()
        : GuiTest::Root(Gui::Box(0, 0, 100, 100))
    {
        becomeRoot();
        GuiManager& manager = GuiManager::instance();
        manager.keyboardFocus(this);
        manager.setFocusScope(*this);
    }

    int fallbackKeys{};
    int navigations{};
    bool consumesShortcuts{};

    bool doHandleShortcutKeyEvent(const GuiKeyEvent& event) override { return consumesShortcuts; }
    bool doHandleKeyEvent(const GuiKeyEvent& event) override
    {
        ++fallbackKeys;
        return false;
    }
    void didHandleFocusNavigation() override { ++navigations; }
};

bool press(Device::KeyCode key, int modifiers = 0, Gui::ButtonState state = Gui::PRESSED)
{
    const DevButtonEvent event(
        key, state == Gui::PRESSED ? DevButtonEvent::PRESS : DevButtonEvent::RELEASE,
        false, {}, 0.0, 0, 0, 1);
    return GuiManager::instance().dispatchKeyEvent(GuiKeyEvent(key, state, modifiers, event));
}

bool type(char character)
{
    const DevButtonEvent event(Device::KeyCode::INVALID, DevButtonEvent::PRESS, false, {}, 0.0, 0, 0, 1, character);
    return GuiManager::instance().dispatchCharEvent(event);
}

} // namespace

//////////////////////////////////////////////////////////////////////////////

TEST(GuiFocusTests, CanTakeFocus_WhenItAcceptedTheFocusAndIsEnabled_IsTrue)
{
    GuiTest::Root root(Gui::Box(0, 0, 100, 100));
    auto* pItem = new GuiTest::Displayable(&root, Gui::Box(0, 0, 10, 10));
    pItem->setAcceptsFocus(true);

    EXPECT_TRUE(GuiManager::instance().canTakeFocus(pItem));
}

TEST(GuiFocusTests, CanTakeFocus_WhenItNeverAcceptedTheFocus_IsFalse)
{
    GuiTest::Root root(Gui::Box(0, 0, 100, 100));
    auto* pItem = new GuiTest::Displayable(&root, Gui::Box(0, 0, 10, 10));

    // An explicit navigation target may name a displayable that does not take keys.
    EXPECT_FALSE(GuiManager::instance().canTakeFocus(pItem));
}

TEST(GuiFocusTests, CanTakeFocus_WhenDisabled_IsFalse)
{
    GuiTest::Root root(Gui::Box(0, 0, 100, 100));
    auto* pItem = new GuiTest::Displayable(&root, Gui::Box(0, 0, 10, 10));
    pItem->setAcceptsFocus(true);

    pItem->setEnabled(false);

    // Being disabled keeps the keys away without each displayable saying so.
    EXPECT_FALSE(GuiManager::instance().canTakeFocus(pItem));

    pItem->setEnabled(true);
    EXPECT_TRUE(GuiManager::instance().canTakeFocus(pItem));
}

TEST(GuiFocusTests, CanTakeFocus_WhileFocusIsSuppressed_IsFalse)
{
    GuiTest::Root root(Gui::Box(0, 0, 100, 100));
    auto* pItem = new GuiTest::Displayable(&root, Gui::Box(0, 0, 10, 10));
    pItem->setAcceptsFocus(true);

    pItem->suppressFocus(true);

    EXPECT_FALSE(GuiManager::instance().canTakeFocus(pItem));
}

TEST(GuiFocusTests, CanTakeFocus_WhenTheDisplayableItselfDeclines_IsFalse)
{
    GuiTest::Root root(Gui::Box(0, 0, 100, 100));
    auto* pItem = new PickyDisplayable(&root, Gui::Box(0, 0, 10, 10));
    pItem->setAcceptsFocus(true);

    ASSERT_TRUE(GuiManager::instance().canTakeFocus(pItem));

    // What it holds, rather than whether it is switched on, is its own to answer.
    pItem->setHasSomethingToDo(false);

    EXPECT_FALSE(GuiManager::instance().canTakeFocus(pItem));
}

TEST(GuiFocusTests, TabFollowsRegistrationOrderAndWrapsPastDisabledControls)
{
    using Device::KeyCode;
    InputRoot root;
    InputControl first(&root), second(&root), third(&root);
    for (GuiDisplayable* control : {&third, &first, &second})
        control->setAcceptsFocus(true);
    first.setEnabled(false);

    EXPECT_TRUE(third.isFocusControl());
    EXPECT_TRUE(press(KeyCode::TAB));
    EXPECT_TRUE(second.isFocusControl());
    EXPECT_TRUE(press(KeyCode::TAB));
    EXPECT_TRUE(third.isFocusControl());
    EXPECT_TRUE(press(KeyCode::TAB, GuiEventBase::SHIFT));
    EXPECT_TRUE(second.isFocusControl());

    EXPECT_FALSE(press(KeyCode::TAB, 0, Gui::RELEASED));
    EXPECT_TRUE(second.isFocusControl());
    EXPECT_EQ(3, root.navigations);
}

TEST(GuiFocusTests, ArrowsFollowExplicitTargetsAndReserveHorizontalKeysForTextInput)
{
    using Device::KeyCode;
    InputRoot root;
    InputControl first(&root), second(&root), third(&root), edit(&root);
    first.setAcceptsFocus(true);
    second.setAcceptsFocus(true);
    third.setAcceptsFocus(true);
    first.setDownNavControl(&third);

    EXPECT_TRUE(press(KeyCode::DOWN_ARROW));
    EXPECT_TRUE(third.isFocusControl());

    GuiManager::instance().charFocus(&edit);
    EXPECT_TRUE(press(KeyCode::LEFT_ARROW));
    EXPECT_TRUE(third.isFocusControl());
    EXPECT_EQ(1, edit.keys);

    EXPECT_TRUE(press(KeyCode::UP_ARROW));
    EXPECT_TRUE(second.isFocusControl());
}

TEST(GuiFocusTests, EnterTriesFocusedThenDefaultAndEscapeRunsItsOwnControl)
{
    using Device::KeyCode;
    InputRoot root;
    InputControl first(&root), accept(&root), cancel(&root);
    first.setAcceptsFocus(true);
    accept.setAcceptsFocus(true);
    accept.defaultControl(true);
    accept.consumesActivation = true;
    cancel.setAcceptsFocus(true);
    cancel.escapeControl(true);
    cancel.consumesActivation = true;

    EXPECT_TRUE(press(KeyCode::ENTER));
    EXPECT_EQ(1, first.activations);
    EXPECT_EQ(1, accept.activations);
    first.consumesActivation = true;
    EXPECT_TRUE(press(KeyCode::ENTER));
    EXPECT_EQ(2, first.activations);
    EXPECT_EQ(1, accept.activations);
    EXPECT_TRUE(press(KeyCode::ESCAPE));
    EXPECT_EQ(1, cancel.activations);

    root.consumesShortcuts = true;
    EXPECT_TRUE(press(KeyCode::ESCAPE));
    EXPECT_EQ(1, cancel.activations);
}

TEST(GuiFocusTests, NavigationStaysInTheRegisteredSubtree)
{
    using Device::KeyCode;
    InputRoot root;
    InputControl outside(&root);
    GuiTest::Displayable menu(&root, Gui::Box(5, 5, 80, 80));
    GuiManager::instance().setFocusScope(menu);
    InputControl first(&menu), second(&menu);
    outside.setAcceptsFocus(true);
    first.setAcceptsFocus(true);
    second.setAcceptsFocus(true);
    first.setRightNavControl(&outside);

    EXPECT_FALSE(outside.isFocusControl());
    EXPECT_TRUE(first.isFocusControl());
    EXPECT_TRUE(press(KeyCode::RIGHT_ARROW));
    EXPECT_TRUE(second.isFocusControl());
    EXPECT_TRUE(press(KeyCode::TAB));
    EXPECT_TRUE(first.isFocusControl());
}

TEST(GuiFocusTests, ClosingDialogRestoresNavigationAndTextFocus)
{
    using Device::KeyCode;
    InputRoot root;
    GuiManager& manager = GuiManager::instance();
    InputControl first(&root), second(&root), menuEdit(&root);
    first.setAcceptsFocus(true);
    second.setAcceptsFocus(true);
    second.escapeControl(true);
    manager.setFocus(&second);
    manager.charFocus(&menuEdit);

    auto* dialog = new InputControl(&root);
    auto* cancel = new InputControl(dialog);
    auto* accept = new InputControl(dialog);
    cancel->setAcceptsFocus(true);
    cancel->escapeControl(true);
    cancel->onExecute = [dialog] { delete dialog; };
    accept->setAcceptsFocus(true);
    accept->defaultControl(true);
    manager.setModalFocusScope(*dialog);

    EXPECT_TRUE(accept->isFocusControl());
    EXPECT_FALSE(second.isFocusControl());
    EXPECT_FALSE(type('a'));
    EXPECT_EQ(0, menuEdit.character);
    EXPECT_TRUE(press(KeyCode::KEY_A));
    EXPECT_EQ(1, dialog->keys);
    EXPECT_EQ(0, root.fallbackKeys);

    EXPECT_TRUE(press(KeyCode::TAB));
    EXPECT_TRUE(cancel->isFocusControl());
    EXPECT_TRUE(press(KeyCode::TAB));
    EXPECT_TRUE(accept->isFocusControl());

    manager.charFocus(accept);
    EXPECT_TRUE(type('b'));
    EXPECT_EQ('b', accept->character);

    EXPECT_TRUE(press(KeyCode::ESCAPE));
    EXPECT_TRUE(second.isFocusControl());
    EXPECT_EQ(0, second.activations);
    EXPECT_TRUE(type('c'));
    EXPECT_EQ('c', menuEdit.character);
}

TEST(GuiFocusTests, DestructionOfThePreviousTextTargetWhileModalClearsTheSavedFocus)
{
    InputRoot root;
    GuiManager& manager = GuiManager::instance();
    auto* menuEdit = new InputControl(&root);
    manager.charFocus(menuEdit);
    auto* dialog = new InputControl(&root);
    manager.setModalFocusScope(*dialog);
    delete menuEdit;
    delete dialog;

    EXPECT_FALSE(manager.charFocusExists());
    EXPECT_FALSE(type('t'));
}

TEST(GuiFocusTests, OverlayTextFocusCanTemporarilyTakePrecedenceOverAModal)
{
    InputRoot root;
    GuiManager& manager = GuiManager::instance();
    InputControl menuEdit(&root), overlay(&root), dialog(&root);
    InputControl dialogEdit(&dialog);
    manager.charFocus(&menuEdit);
    manager.setModalFocusScope(dialog);
    manager.charFocus(&dialogEdit);

    manager.setCharFocusOverride(overlay);
    EXPECT_TRUE(type('x'));
    EXPECT_EQ('x', overlay.character);
    EXPECT_EQ(0, dialogEdit.character);

    manager.charFocus(&overlay);
    manager.clearCharFocusOverride(overlay);
    EXPECT_TRUE(type('y'));
    EXPECT_EQ('y', dialogEdit.character);
    EXPECT_EQ(0, menuEdit.character);
}
