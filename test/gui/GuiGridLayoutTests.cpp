#include <gtest/gtest.h>

#include "TestDisplayable.hpp"

#include "gui/Layout.hpp"

#include <memory>

namespace
{

// A displayable of a fixed preferred size, built at the origin so that the layout
// moving it is unmistakable.
GuiTest::Displayable* itemOfSize(GuiDisplayable* pParent, const Gui::Size& size)
{
    auto* pItem = new GuiTest::Displayable(pParent, Gui::Box(Gui::Coord(0, 0), size));
    pItem->setSizeHint(size);
    return pItem;
}

} // namespace

TEST(GuiGridLayoutTests, SizeHint_IsTheWidestColumnsAndTallestRowsPlusSpacing)
{
    GuiTest::Root root(Gui::Box(0, 0, 500, 500));
    GuiGridLayout layout(5, 3);

    layout.add(itemOfSize(&root, Gui::Size(30, 10)), 0, 0);
    layout.add(itemOfSize(&root, Gui::Size(40, 20)), 0, 1);
    layout.add(itemOfSize(&root, Gui::Size(70, 15)), 1, 0);
    layout.add(itemOfSize(&root, Gui::Size(20, 25)), 1, 1);

    EXPECT_EQ(2u, layout.rowCount());
    EXPECT_EQ(2u, layout.columnCount());

    // Columns 70 and 40 with 5 between, rows 20 and 25 with 3 between.
    EXPECT_EQ(Gui::Size(115, 48), layout.sizeHint());
}

TEST(GuiGridLayoutTests, SizeHint_WithNothingInIt_IsNothing)
{
    GuiGridLayout layout(5, 5);

    EXPECT_EQ(0u, layout.rowCount());
    EXPECT_EQ(0u, layout.columnCount());
    EXPECT_EQ(Gui::Size(0, 0), layout.sizeHint());
}

TEST(GuiGridLayoutTests, SetGeometry_LinesTheColumnsUpDownEveryRow)
{
    GuiTest::Root root(Gui::Box(0, 0, 500, 500));
    GuiGridLayout layout(5, 3);

    GuiDisplayable* pNarrow = itemOfSize(&root, Gui::Size(30, 10));
    GuiDisplayable* pRight = itemOfSize(&root, Gui::Size(40, 10));
    GuiDisplayable* pWide = itemOfSize(&root, Gui::Size(70, 10));
    GuiDisplayable* pBelowRight = itemOfSize(&root, Gui::Size(20, 10));

    layout.add(pNarrow, 0, 0);
    layout.add(pRight, 0, 1);
    layout.add(pWide, 1, 0);
    layout.add(pBelowRight, 1, 1);

    layout.setGeometry(Gui::Box(Gui::Coord(100, 200), layout.sizeHint()));

    // The first column is as wide as the widest in it, so the second starts at the
    // same x in both rows.
    EXPECT_EQ(Gui::Coord(100, 200), pNarrow->relativeBoundary().minCorner());
    EXPECT_EQ(Gui::Coord(175, 200), pRight->relativeBoundary().minCorner());
    EXPECT_EQ(Gui::Coord(100, 213), pWide->relativeBoundary().minCorner());
    EXPECT_EQ(Gui::Coord(175, 213), pBelowRight->relativeBoundary().minCorner());
}

TEST(GuiGridLayoutTests, SetGeometry_WithoutAnAlignment_FillsTheCell)
{
    GuiTest::Root root(Gui::Box(0, 0, 500, 500));
    GuiGridLayout layout;

    GuiDisplayable* pSmall = itemOfSize(&root, Gui::Size(30, 10));
    layout.add(pSmall, 0, 0);
    layout.add(itemOfSize(&root, Gui::Size(70, 40)), 1, 0);

    layout.setGeometry(Gui::Box(Gui::Coord(0, 0), layout.sizeHint()));

    // The column is 70 wide because of the row below, and the cell is taken whole.
    EXPECT_EQ(Gui::Size(70, 10), pSmall->size());
}

TEST(GuiGridLayoutTests, SetGeometry_AlignedOnOneAxis_KeepsItsExtentOnThatAxisOnly)
{
    GuiTest::Root root(Gui::Box(0, 0, 500, 500));
    GuiGridLayout layout;

    GuiDisplayable* pShort = itemOfSize(&root, Gui::Size(30, 10));
    layout.add(pShort, 0, 0, Gui::AlignTop);
    layout.add(itemOfSize(&root, Gui::Size(70, 40)), 0, 1);

    layout.setGeometry(Gui::Box(Gui::Coord(0, 0), layout.sizeHint()));

    // The row is 40 tall, but a vertical flag means it keeps its own height and
    // sits at the top. Nothing was said about the width, so it fills its column.
    EXPECT_EQ(Gui::Size(30, 10), pShort->size());
    EXPECT_EQ(Gui::Coord(0, 0), pShort->relativeBoundary().minCorner());
}

TEST(GuiGridLayoutTests, SetGeometry_AlignedToTheFarSide_SitsAgainstIt)
{
    GuiTest::Root root(Gui::Box(0, 0, 500, 500));
    GuiGridLayout layout;

    GuiDisplayable* pBottomRight = itemOfSize(&root, Gui::Size(30, 10));
    layout.add(pBottomRight, 0, 0, Gui::AlignRight | Gui::AlignBottom);
    layout.add(itemOfSize(&root, Gui::Size(70, 40)), 1, 0);

    layout.setGeometry(Gui::Box(Gui::Coord(0, 0), layout.sizeHint()));

    // A 70x10 cell holding something 30x10, pushed to the far corner of it.
    EXPECT_EQ(Gui::Coord(40, 0), pBottomRight->relativeBoundary().minCorner());
    EXPECT_EQ(Gui::Size(30, 10), pBottomRight->size());
}

TEST(GuiGridLayoutTests, SetGeometry_Centred_SitsInTheMiddleOfTheCell)
{
    GuiTest::Root root(Gui::Box(0, 0, 500, 500));
    GuiGridLayout layout;

    GuiDisplayable* pMiddle = itemOfSize(&root, Gui::Size(30, 10));
    layout.add(pMiddle, 0, 0, Gui::AlignCenter);
    layout.add(itemOfSize(&root, Gui::Size(70, 30)), 1, 0);

    layout.setGeometry(Gui::Box(Gui::Coord(0, 0), layout.sizeHint()));

    EXPECT_EQ(Gui::Coord(20, 0), pMiddle->relativeBoundary().minCorner());
}

TEST(GuiGridLayoutTests, MinimumHeight_HoldsTheRowOpenAndIsOverruledByAnythingTaller)
{
    GuiTest::Root root(Gui::Box(0, 0, 500, 500));
    GuiGridLayout layout(0, 4);

    GuiDisplayable* pSecondRow = itemOfSize(&root, Gui::Size(30, 10));
    layout.add(itemOfSize(&root, Gui::Size(30, 10)), 0, 0);
    layout.add(pSecondRow, 1, 0);

    layout.setRowMinimumHeight(0, 25);
    layout.setGeometry(Gui::Box(Gui::Coord(0, 0), layout.sizeHint()));

    // The first row is held to 25 rather than the 10 in it, so the second starts
    // 25 + 4 down.
    EXPECT_EQ(Gui::Coord(0, 29), pSecondRow->relativeBoundary().minCorner());

    layout.setRowMinimumHeight(0, 5);
    layout.setGeometry(Gui::Box(Gui::Coord(0, 0), layout.sizeHint()));

    // A floor below what the row holds says nothing.
    EXPECT_EQ(Gui::Coord(0, 14), pSecondRow->relativeBoundary().minCorner());
}

TEST(GuiGridLayoutTests, MinimumWidth_CountsTowardsTheColumnsEvenWithNothingInThem)
{
    GuiGridLayout layout(3, 0);

    layout.setColumnMinimumWidth(0, 10);
    layout.setColumnMinimumWidth(1, 20);

    EXPECT_EQ(2u, layout.columnCount());
    EXPECT_EQ(Gui::Size(33, 0), layout.sizeHint());
}

TEST(GuiGridLayoutTests, EmptyCells_LeaveTheirRoomBehind)
{
    GuiTest::Root root(Gui::Box(0, 0, 500, 500));
    GuiGridLayout layout;

    GuiDisplayable* pLast = itemOfSize(&root, Gui::Size(10, 10));
    layout.add(itemOfSize(&root, Gui::Size(30, 20)), 0, 0);
    layout.add(pLast, 2, 2);

    layout.setGeometry(Gui::Box(Gui::Coord(0, 0), layout.sizeHint()));

    // Row 1 and column 1 hold nothing, so they take no room, but they are still
    // counted and the cell after them starts past the ones that do.
    EXPECT_EQ(3u, layout.rowCount());
    EXPECT_EQ(3u, layout.columnCount());
    EXPECT_EQ(Gui::Coord(30, 20), pLast->relativeBoundary().minCorner());
}

TEST(GuiGridLayoutTests, NestedLayout_IsGivenItsCell)
{
    GuiTest::Root root(Gui::Box(0, 0, 500, 500));
    GuiGridLayout layout(5, 0);

    GuiDisplayable* pInner = itemOfSize(&root, Gui::Size(20, 10));
    auto pRow = std::make_unique<GuiBoxLayout>(GuiBoxLayout::Direction::HORIZONTAL);
    pRow->add(pInner);

    layout.add(itemOfSize(&root, Gui::Size(30, 10)), 0, 0);
    layout.add(std::move(pRow), 0, 1);

    layout.setGeometry(Gui::Box(Gui::Coord(100, 100), layout.sizeHint()));

    EXPECT_EQ(Gui::Coord(135, 100), pInner->relativeBoundary().minCorner());
}

TEST(GuiGridLayoutTests, SetGeometry_AskedTwice_PutsEverythingBackWhereItWas)
{
    GuiTest::Root root(Gui::Box(0, 0, 500, 500));
    GuiGridLayout layout(5, 5);

    GuiDisplayable* pItem = itemOfSize(&root, Gui::Size(30, 10));
    layout.add(pItem, 1, 1);
    layout.add(itemOfSize(&root, Gui::Size(40, 20)), 0, 0);

    const Gui::Box box(Gui::Coord(10, 10), layout.sizeHint());
    layout.setGeometry(box);
    const Gui::Box first = pItem->relativeBoundary();

    layout.setGeometry(box);

    EXPECT_EQ(first, pItem->relativeBoundary());
}
