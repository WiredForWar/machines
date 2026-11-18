#include <gtest/gtest.h>

#include "TestDisplayable.hpp"

#include "gui/ScrollBar.hpp"
#include "gui/ScrollableList.hpp"

#include <vector>

namespace
{

class TestScrollBar : public GuiVerticalScrollBar
{
public:
    using GuiVerticalScrollBar::GuiVerticalScrollBar;
    using GuiVerticalScrollBar::boxRelPosition;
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
