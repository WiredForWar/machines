#include <gtest/gtest.h>

#include "TestDisplayable.hpp"

#include "gui/Container.hpp"
#include "gui/Layout.hpp"

#include <memory>

namespace
{

using Direction = GuiBoxLayout::Direction;

// A displayable of a fixed preferred size, built at the container's corner so that
// the layout moving it is unmistakable.
GuiTest::Displayable* itemOfSize(GuiDisplayable* pParent, const Gui::Size& size)
{
    auto* pItem = new GuiTest::Displayable(pParent, Gui::Box(Gui::Coord(0, 0), size));
    pItem->setSizeHint(size);
    return pItem;
}

} // namespace

TEST(GuiContainerTests, SetLayout_PlacesTheChildrenStraightAway)
{
    GuiTest::Root root(Gui::Box(0, 0, 500, 500));
    auto* pContainer = new GuiContainer(&root, Gui::Box(Gui::Coord(10, 20), Gui::Size(100, 200)));

    GuiDisplayable* pFirst = itemOfSize(pContainer, Gui::Size(40, 10));
    GuiDisplayable* pSecond = itemOfSize(pContainer, Gui::Size(40, 30));

    ASSERT_FALSE(pContainer->hasLayout());

    auto pLayout = std::make_unique<GuiBoxLayout>(Direction::VERTICAL, 5);
    pLayout->add(pFirst);
    pLayout->add(pSecond);
    pContainer->setLayout(std::move(pLayout));

    EXPECT_TRUE(pContainer->hasLayout());

    // The layout works from the container's corner, so the children sit against it.
    EXPECT_EQ(Gui::Coord(10, 20), pFirst->absoluteBoundary().minCorner());
    EXPECT_EQ(Gui::Coord(10, 35), pSecond->absoluteBoundary().minCorner());
}

TEST(GuiContainerTests, SetLayout_GivesEachChildTheFullWidthAcross)
{
    GuiTest::Root root(Gui::Box(0, 0, 500, 500));
    auto* pContainer = new GuiContainer(&root, Gui::Box(Gui::Coord(0, 0), Gui::Size(100, 200)));

    GuiDisplayable* pItem = itemOfSize(pContainer, Gui::Size(40, 10));

    auto pLayout = std::make_unique<GuiBoxLayout>(Direction::VERTICAL);
    pLayout->add(pItem);
    pContainer->setLayout(std::move(pLayout));

    EXPECT_EQ(Gui::Size(100, 10), pItem->size());
}

TEST(GuiContainerTests, Resize_LaysTheChildrenOutAgain)
{
    GuiTest::Root root(Gui::Box(0, 0, 500, 500));
    auto* pContainer = new GuiContainer(&root, Gui::Box(Gui::Coord(0, 0), Gui::Size(100, 200)));

    GuiDisplayable* pItem = itemOfSize(pContainer, Gui::Size(40, 10));

    auto pLayout = std::make_unique<GuiBoxLayout>(Direction::VERTICAL);
    pLayout->add(pItem);
    pContainer->setLayout(std::move(pLayout));

    ASSERT_EQ(Gui::Size(100, 10), pItem->size());

    pContainer->setRelativeBoundary(Gui::Box(Gui::Coord(0, 0), Gui::Size(250, 200)));

    // Being resized is what drives the layout again; nothing else asked it to.
    EXPECT_EQ(Gui::Size(250, 10), pItem->size());
}

TEST(GuiContainerTests, Move_LeavesTheLayoutAloneAndTakesTheChildrenAlong)
{
    GuiTest::Root root(Gui::Box(0, 0, 500, 500));
    auto* pContainer = new GuiContainer(&root, Gui::Box(Gui::Coord(0, 0), Gui::Size(100, 200)));

    GuiDisplayable* pItem = itemOfSize(pContainer, Gui::Size(40, 10));

    auto pLayout = std::make_unique<GuiBoxLayout>(Direction::VERTICAL);
    pLayout->add(pItem);
    pContainer->setLayout(std::move(pLayout));

    pContainer->setRelativeBoundary(Gui::Box(Gui::Coord(30, 40), Gui::Size(100, 200)));

    EXPECT_EQ(Gui::Coord(30, 40), pItem->absoluteBoundary().minCorner());
}

TEST(GuiContainerTests, SizeHint_IsTheLayoutsOnceThereIsOne)
{
    GuiTest::Root root(Gui::Box(0, 0, 500, 500));
    auto* pContainer = new GuiContainer(&root, Gui::Box(Gui::Coord(0, 0), Gui::Size(100, 200)));

    // With nothing placing the children it can only report the size it was built with.
    EXPECT_EQ(Gui::Size(100, 200), pContainer->sizeHint());

    auto pLayout = std::make_unique<GuiBoxLayout>(Direction::VERTICAL, 5);
    pLayout->add(itemOfSize(pContainer, Gui::Size(40, 10)));
    pLayout->add(itemOfSize(pContainer, Gui::Size(70, 30)));
    pContainer->setLayout(std::move(pLayout));

    EXPECT_EQ(Gui::Size(70, 45), pContainer->sizeHint());
    EXPECT_EQ(Gui::Size(70, 45), pContainer->minimumSizeHint());
}

TEST(GuiContainerTests, SetLayout_DropsTheOneThatWasPlacingTheChildren)
{
    GuiTest::Root root(Gui::Box(0, 0, 500, 500));
    auto* pContainer = new GuiContainer(&root, Gui::Box(Gui::Coord(0, 0), Gui::Size(100, 200)));

    GuiDisplayable* pFirst = itemOfSize(pContainer, Gui::Size(40, 10));
    GuiDisplayable* pSecond = itemOfSize(pContainer, Gui::Size(40, 30));

    auto pDown = std::make_unique<GuiBoxLayout>(Direction::VERTICAL);
    pDown->add(pFirst);
    pDown->add(pSecond);
    pContainer->setLayout(std::move(pDown));

    ASSERT_EQ(Gui::Coord(0, 10), pSecond->relativeBoundary().minCorner());

    auto pAcross = std::make_unique<GuiBoxLayout>(Direction::HORIZONTAL);
    pAcross->add(pFirst);
    pAcross->add(pSecond);
    pContainer->setLayout(std::move(pAcross));

    EXPECT_EQ(Gui::Coord(40, 0), pSecond->relativeBoundary().minCorner());
}
