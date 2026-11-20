#include <gtest/gtest.h>

#include "TestDisplayable.hpp"

#include "gui/Manager.hpp"
#include "gui/ScrollBar.hpp"
#include "gui/ScrollableList.hpp"

#include <optional>
#include <vector>

namespace
{

class TestScrollBar : public GuiVerticalScrollBar
{
public:
    using GuiVerticalScrollBar::GuiVerticalScrollBar;
    using GuiVerticalScrollBar::boxRelPosition;
};

struct ScrollHit
{
    Gui::Coord position;
    Gui::ScrollState direction;
    bool shift;
};

class ScrollReceiver : public GuiTest::Displayable
{
public:
    using GuiTest::Displayable::Displayable;

    void doHandleMouseScrollEvent(GuiMouseEvent* event) override
    {
        hit = ScrollHit{event->coord(), event->scrollDirection(), event->isShiftPressed()};
        if (consumesWheel)
            event->accept();
    }

    bool consumesWheel{};
    std::optional<ScrollHit> hit{};
};

class ScrollArea : public GuiSimpleScrollableList
{
public:
    using GuiSimpleScrollableList::GuiSimpleScrollableList;

    void doHandleMouseScrollEvent(GuiMouseEvent* event) override
    {
        position = event->coord();
        GuiSimpleScrollableList::doHandleMouseScrollEvent(event);
    }

    std::optional<Gui::Coord> position{};
};

std::vector<GuiTest::Displayable*> addItems(GuiSimpleScrollableList& list, std::size_t count)
{
    std::vector<GuiTest::Displayable*> items;
    for (std::size_t i = 0; i < count; ++i)
    {
        items.push_back(new GuiTest::Displayable(&list, Gui::Box(0, 0, 10, 10)));
        list.childAdded();
    }
    return items;
}

} // namespace

TEST(GuiScrollableListTests, GrowingAScrolledListClampsItsOffsetAndUpdatesTheThumb)
{
    GuiTest::Root root(Gui::Box(0, 0, 100, 100));
    GuiSimpleScrollableList list(&root, Gui::Box(0, 0, 10, 20), 10, 10, 1);
    TestScrollBar bar(&root, Gui::Box(20, 0, 32, 100), &list);
    const auto items = addItems(list, 5);
    list.scrollToEnd();
    ASSERT_EQ(3u, list.scrollOffset());
    EXPECT_EQ(60, bar.boxRelPosition().minCorner().y());

    list.setRelativeBoundary(Gui::Box(0, 0, 10, 40));

    EXPECT_EQ(4u, list.visiblePositions());
    EXPECT_EQ(1u, list.scrollOffset());
    EXPECT_FALSE(items[0]->isVisible());
    EXPECT_TRUE(items[1]->isVisible());
    EXPECT_EQ(Gui::Coord(0, 0), items[1]->relativeCoord());
    EXPECT_TRUE(items[4]->isVisible());
    EXPECT_EQ(Gui::Coord(0, 30), items[4]->relativeCoord());
    EXPECT_TRUE(list.canScrollBackward());
    EXPECT_FALSE(list.canScrollFoward());
    EXPECT_EQ(20, bar.boxRelPosition().minCorner().y());
    EXPECT_EQ(80, bar.boxRelPosition().height());

    list.setRelativeBoundary(Gui::Box(0, 0, 10, 50));

    EXPECT_EQ(0u, list.scrollOffset());
    EXPECT_TRUE(items[0]->isVisible());
    EXPECT_FALSE(list.canScroll());
    EXPECT_EQ(100, bar.boxRelPosition().height());
}

TEST(GuiScrollableListTests, NarrowingTheViewportReflowsItemsAndAllowsFurtherScrolling)
{
    GuiTest::Root root(Gui::Box(0, 0, 100, 100));
    GuiSimpleScrollableList list(&root, Gui::Box(0, 0, 20, 20), 10, 10, 2);
    TestScrollBar bar(&root, Gui::Box(30, 0, 42, 100), &list);
    const auto items = addItems(list, 7);
    list.scrollFoward();
    ASSERT_EQ(2u, list.scrollOffset());
    ASSERT_EQ(Gui::Coord(10, 0), items[3]->relativeCoord());

    list.setRelativeBoundary(Gui::Box(0, 0, 10, 20));

    EXPECT_EQ(2u, list.visiblePositions());
    EXPECT_EQ(2u, list.scrollOffset());
    EXPECT_EQ(Gui::Coord(0, 10), items[3]->relativeCoord());
    EXPECT_FALSE(items[4]->isVisible());
    EXPECT_TRUE(list.canScrollFoward());

    list.scrollToEnd();

    EXPECT_TRUE(items[6]->isVisible());
    EXPECT_EQ(100, bar.boxRelPosition().maxCorner().y());
}

TEST(GuiScrollableListTests, AVerySmallViewportKeepsTheLastItemReachable)
{
    GuiTest::Root root(Gui::Box(0, 0, 100, 100));
    GuiSimpleScrollableList list(&root, Gui::Box(0, 0, 10, 20), 10, 10, 2);
    TestScrollBar bar(&root, Gui::Box(20, 0, 32, 100), &list);
    const auto items = addItems(list, 4);
    list.scrollToEnd();

    list.setRelativeBoundary(Gui::Box(0, 0, 10, 10));
    list.scrollFoward();

    EXPECT_EQ(3u, list.scrollOffset());
    EXPECT_TRUE(items[3]->isVisible());
    EXPECT_FALSE(list.canScrollFoward());

    list.setRelativeBoundary(Gui::Box(0, 0, 10, 0));

    EXPECT_EQ(0u, list.visiblePositions());
    EXPECT_FALSE(list.canScroll());
    EXPECT_FALSE(items[3]->isVisible());
    EXPECT_EQ(100, bar.boxRelPosition().height());

    list.setRelativeBoundary(Gui::Box(0, 0, 10, 10));

    EXPECT_EQ(3u, list.scrollOffset());
    EXPECT_TRUE(items[3]->isVisible());
    EXPECT_TRUE(list.canScrollBackward());
}


TEST(GuiScrollableListTests, WheelBubblesThroughNestedChildrenAndStopsAtTheFirstScrollAreaThatCanScroll)
{
    GuiTest::Root root(Gui::Box(25, 30, 125, 130));
    root.becomeRoot();
    ScrollReceiver parent(&root, Gui::Box(10, 20, 70, 90));
    parent.consumesWheel = true;
    ScrollArea list(&parent, Gui::Box(7, 8, 27, 48), 20, 20, 1);
    const auto items = addItems(list, 3);
    ScrollReceiver leaf(items.front(), Gui::Box(2, 4, 9, 9));

    const GuiMouseEvent wheel(
        Gui::Coord(47, 65), Gui::NO_CHANGE, Gui::NO_CHANGE, Gui::ScrollState::SCROLL_DOWN, GuiEventBase::SHIFT);
    GuiManager& manager = GuiManager::instance();
    EXPECT_TRUE(manager.dispatchMouseWheelEvent(wheel));
    EXPECT_EQ(1u, list.scrollOffset());
    ASSERT_TRUE(leaf.hit);
    EXPECT_EQ(Gui::Coord(3, 3), leaf.hit->position);
    EXPECT_EQ(Gui::ScrollState::SCROLL_DOWN, leaf.hit->direction);
    EXPECT_TRUE(leaf.hit->shift);
    EXPECT_EQ(Gui::Coord(5, 7), list.position);
    EXPECT_FALSE(parent.hit);

    EXPECT_TRUE(manager.dispatchMouseWheelEvent(wheel));
    EXPECT_EQ(1u, list.scrollOffset());
    ASSERT_TRUE(parent.hit);
    EXPECT_EQ(Gui::Coord(12, 15), parent.hit->position);
    EXPECT_EQ(Gui::Coord(47, 65), wheel.coord());
    EXPECT_FALSE(wheel.isAccepted());
}

TEST(GuiScrollableListTests, WheelCannotReachTheMenuBehindAModal)
{
    GuiTest::Root root(Gui::Box(0, 0, 100, 100));
    root.becomeRoot();
    ScrollReceiver menu(&root, Gui::Box(0, 0, 100, 100));
    menu.consumesWheel = true;
    ScrollReceiver dialog(&root, Gui::Box(20, 20, 70, 70));
    GuiManager& manager = GuiManager::instance();
    manager.setModalFocusScope(dialog);

    const GuiMouseEvent inside(
        Gui::Coord(25, 27), Gui::NO_CHANGE, Gui::NO_CHANGE, Gui::ScrollState::SCROLL_DOWN, 0);
    const GuiMouseEvent outside(
        Gui::Coord(5, 7), Gui::NO_CHANGE, Gui::NO_CHANGE, Gui::ScrollState::SCROLL_DOWN, 0);
    EXPECT_FALSE(manager.dispatchMouseWheelEvent(inside));
    ASSERT_TRUE(dialog.hit);
    EXPECT_EQ(Gui::Coord(5, 7), dialog.hit->position);
    EXPECT_FALSE(manager.dispatchMouseWheelEvent(outside));
    EXPECT_FALSE(menu.hit);
}
