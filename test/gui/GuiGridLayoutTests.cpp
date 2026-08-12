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

namespace
{

// A displayable whose text sits a fixed way down whatever height it is given, which
// is what a control with a border and a font of its own behaves like.
class TextItem : public GuiTest::Displayable
{
public:
    TextItem(GuiDisplayable* pParent, const Gui::Size& size, int baseline)
        : GuiTest::Displayable(pParent, Gui::Box(Gui::Coord(0, 0), size))
        , baseline_(baseline)
    {
        setSizeHint(size);
    }

    int baselineAt(MATHEX_SCALAR /*height*/) const override { return baseline_; }

private:
    int baseline_{};
};

} // namespace

TEST(GuiGridLayoutTests, Baseline_DropsTheShallowerOneOntoTheRowsLine)
{
    GuiTest::Root root(Gui::Box(0, 0, 500, 500));
    GuiGridLayout layout;

    // Two things whose text sits at different depths in them. The deeper of the two
    // sets the row's line and stays put; the other drops to meet it.
    auto* pDeep = new TextItem(&root, Gui::Size(30, 20), 14);
    auto* pShallow = new TextItem(&root, Gui::Size(30, 20), 9);

    layout.add(pDeep, 0, 0, Gui::AlignBaseline);
    layout.add(pShallow, 0, 1, Gui::AlignBaseline);

    layout.setGeometry(Gui::Box(Gui::Coord(0, 100), layout.sizeHint()));

    EXPECT_EQ(100, pDeep->relativeBoundary().minCorner().y());
    EXPECT_EQ(105, pShallow->relativeBoundary().minCorner().y());

    // Which is the point: the two lines of text end up at the same y.
    EXPECT_EQ(
        pDeep->relativeBoundary().minCorner().y() + pDeep->baselineAt(20),
        pShallow->relativeBoundary().minCorner().y() + pShallow->baselineAt(20));
}

TEST(GuiGridLayoutTests, Baseline_LeavesAloneWhatDidNotAskAndWhatHasNoText)
{
    GuiTest::Root root(Gui::Box(0, 0, 500, 500));
    GuiGridLayout layout;

    auto* pText = new TextItem(&root, Gui::Size(30, 20), 14);
    GuiDisplayable* pPlain = itemOfSize(&root, Gui::Size(30, 20));
    auto* pNotAsked = new TextItem(&root, Gui::Size(30, 20), 5);

    layout.add(pText, 0, 0, Gui::AlignBaseline);
    layout.add(pPlain, 0, 1, Gui::AlignBaseline);
    layout.add(pNotAsked, 0, 2);

    layout.setGeometry(Gui::Box(Gui::Coord(0, 0), layout.sizeHint()));

    // A displayable with no text to line up says so, and is placed as it would have
    // been; so is one that never asked.
    EXPECT_EQ(-1, pPlain->baselineAt(20));
    EXPECT_EQ(0, pPlain->relativeBoundary().minCorner().y());
    EXPECT_EQ(0, pNotAsked->relativeBoundary().minCorner().y());
}

TEST(GuiGridLayoutTests, Baseline_IsWorkedOutRowByRow)
{
    GuiTest::Root root(Gui::Box(0, 0, 500, 500));
    GuiGridLayout layout(0, 4);

    auto* pFirstRow = new TextItem(&root, Gui::Size(30, 20), 6);
    auto* pSecondRow = new TextItem(&root, Gui::Size(30, 20), 6);

    layout.add(pFirstRow, 0, 0, Gui::AlignBaseline);
    layout.add(new TextItem(&root, Gui::Size(30, 20), 11), 0, 1, Gui::AlignBaseline);
    layout.add(pSecondRow, 1, 0, Gui::AlignBaseline);

    layout.setGeometry(Gui::Box(Gui::Coord(0, 0), layout.sizeHint()));

    // The first row's deeper neighbour pushes it down five; the second row has no
    // such neighbour, so it sits where its own row starts.
    EXPECT_EQ(5, pFirstRow->relativeBoundary().minCorner().y());
    EXPECT_EQ(24, pSecondRow->relativeBoundary().minCorner().y());
}

TEST(GuiGridLayoutTests, Stretch_SharesTheSpareRoomBetweenTheColumnsThatAskedForIt)
{
    GuiTest::Root root(Gui::Box(0, 0, 500, 500));
    GuiGridLayout layout(10, 0);

    GuiDisplayable* pLeft = itemOfSize(&root, Gui::Size(30, 10));
    GuiDisplayable* pMiddle = itemOfSize(&root, Gui::Size(30, 10));
    GuiDisplayable* pFixed = itemOfSize(&root, Gui::Size(50, 10));

    layout.add(pLeft, 0, 0);
    layout.add(pMiddle, 0, 1);
    layout.add(pFixed, 0, 2);

    layout.setColumnStretch(0, 1);
    layout.setColumnStretch(1, 1);

    // Wanted 30 + 30 + 50 and two gaps of ten, so 130 in a box of 230 leaves 100 to
    // share, fifty each. The column that did not ask keeps to its width.
    layout.setGeometry(Gui::Box(Gui::Coord(0, 0), Gui::Size(230, 10)));

    EXPECT_EQ(Gui::Size(80, 10), pLeft->size());
    EXPECT_EQ(Gui::Size(80, 10), pMiddle->size());
    EXPECT_EQ(Gui::Size(50, 10), pFixed->size());

    EXPECT_EQ(0, pLeft->relativeBoundary().minCorner().x());
    EXPECT_EQ(90, pMiddle->relativeBoundary().minCorner().x());
    EXPECT_EQ(180, pFixed->relativeBoundary().minCorner().x());
}

TEST(GuiGridLayoutTests, Stretch_InProportion)
{
    GuiTest::Root root(Gui::Box(0, 0, 500, 500));
    GuiGridLayout layout;

    GuiDisplayable* pOne = itemOfSize(&root, Gui::Size(10, 10));
    GuiDisplayable* pThree = itemOfSize(&root, Gui::Size(10, 10));

    layout.add(pOne, 0, 0);
    layout.add(pThree, 0, 1);
    layout.setColumnStretch(0, 1);
    layout.setColumnStretch(1, 3);

    // Twenty wanted in a hundred leaves eighty, split one to three.
    layout.setGeometry(Gui::Box(Gui::Coord(0, 0), Gui::Size(100, 10)));

    EXPECT_EQ(Gui::Size(30, 10), pOne->size());
    EXPECT_EQ(Gui::Size(70, 10), pThree->size());
}

TEST(GuiGridLayoutTests, Stretch_KeepsToWholePixels)
{
    GuiTest::Root root(Gui::Box(0, 0, 500, 500));
    GuiGridLayout layout;

    GuiDisplayable* pFirst = itemOfSize(&root, Gui::Size(10, 10));
    GuiDisplayable* pLast = itemOfSize(&root, Gui::Size(10, 10));

    layout.add(pFirst, 0, 0);
    layout.add(pLast, 0, 1);
    layout.setColumnStretch(0, 1);
    layout.setColumnStretch(1, 1);

    // Twenty wanted in forty five leaves twenty five, which does not halve. The odd
    // pixel goes to the last that asked rather than to half a pixel each.
    layout.setGeometry(Gui::Box(Gui::Coord(0, 0), Gui::Size(45, 10)));

    EXPECT_EQ(22, pFirst->size().width());
    EXPECT_EQ(23, pLast->size().width());
    EXPECT_EQ(45, pFirst->size().width() + pLast->size().width());
}

TEST(GuiGridLayoutTests, Stretch_SaysNothingWhenThereIsNoRoomToShare)
{
    GuiTest::Root root(Gui::Box(0, 0, 500, 500));
    GuiGridLayout layout;

    GuiDisplayable* pItem = itemOfSize(&root, Gui::Size(30, 10));
    layout.add(pItem, 0, 0);
    layout.setColumnStretch(0, 1);

    // Given exactly what it wanted, and given less than that, a stretching column is
    // no different from one that never asked.
    layout.setGeometry(Gui::Box(Gui::Coord(0, 0), layout.sizeHint()));
    EXPECT_EQ(30, pItem->size().width());

    layout.setGeometry(Gui::Box(Gui::Coord(0, 0), Gui::Size(20, 10)));
    EXPECT_EQ(30, pItem->size().width());
}

TEST(GuiGridLayoutTests, Stretch_LeavesTheSizeHintAlone)
{
    GuiTest::Root root(Gui::Box(0, 0, 500, 500));
    GuiGridLayout layout(10, 0);

    layout.add(itemOfSize(&root, Gui::Size(30, 10)), 0, 0);
    layout.add(itemOfSize(&root, Gui::Size(50, 10)), 0, 1);
    layout.setColumnStretch(0, 1);

    // What it would like is what its contents need; stretch is about what to do with
    // more room than that, so it says nothing here.
    EXPECT_EQ(Gui::Size(90, 10), layout.sizeHint());
}

TEST(GuiGridLayoutTests, Stretch_CountsTowardsTheColumnsEvenWithNothingInThem)
{
    GuiGridLayout layout;

    layout.setColumnStretch(2, 1);

    EXPECT_EQ(3u, layout.columnCount());
}

TEST(GuiGridLayoutTests, Span_TakesTheCellsItCoversAndTheSpacingBetweenThem)
{
    GuiTest::Root root(Gui::Box(0, 0, 500, 500));
    GuiGridLayout layout(10, 4);

    GuiDisplayable* pSpanning = itemOfSize(&root, Gui::Size(20, 5));
    layout.add(itemOfSize(&root, Gui::Size(30, 10)), 0, 0);
    layout.add(itemOfSize(&root, Gui::Size(50, 10)), 0, 1);
    layout.add(pSpanning, 1, 0, 1, 2);

    layout.setGeometry(Gui::Box(Gui::Coord(0, 0), layout.sizeHint()));

    // Columns of 30 and 50 with ten between them, so the two of them come to 90.
    EXPECT_EQ(Gui::Box(Gui::Coord(0, 14), Gui::Size(90, 5)), pSpanning->relativeBoundary());
}

TEST(GuiGridLayoutTests, Span_AsksNothingOfAnySingleColumnItCovers)
{
    GuiTest::Root root(Gui::Box(0, 0, 500, 500));
    GuiGridLayout layout(10, 0);

    GuiDisplayable* pNarrow = itemOfSize(&root, Gui::Size(30, 10));
    layout.add(pNarrow, 1, 0);
    layout.add(itemOfSize(&root, Gui::Size(50, 10)), 1, 1);
    layout.add(itemOfSize(&root, Gui::Size(85, 10)), 0, 0, 1, 2);

    layout.setGeometry(Gui::Box(Gui::Coord(0, 0), layout.sizeHint()));

    // The heading is wide, but the columns under it already come to 90 between them,
    // so it leaves them the widths their own contents asked for.
    EXPECT_EQ(Gui::Size(90, 20), layout.sizeHint());
    EXPECT_EQ(30, pNarrow->size().width());
}

TEST(GuiGridLayoutTests, Span_WidensTheLastColumnItCoversWhenTheyAreNotEnough)
{
    GuiTest::Root root(Gui::Box(0, 0, 500, 500));
    GuiGridLayout layout(10, 0);

    GuiDisplayable* pNarrow = itemOfSize(&root, Gui::Size(30, 10));
    GuiDisplayable* pSecond = itemOfSize(&root, Gui::Size(50, 10));
    layout.add(pNarrow, 1, 0);
    layout.add(pSecond, 1, 1);
    layout.add(itemOfSize(&root, Gui::Size(120, 10)), 0, 0, 1, 2);

    layout.setGeometry(Gui::Box(Gui::Coord(0, 0), layout.sizeHint()));

    // Ninety between them against the hundred and twenty wanted, so the thirty short
    // goes to the second column and the first is left where it lines up.
    EXPECT_EQ(Gui::Size(120, 20), layout.sizeHint());
    EXPECT_EQ(30, pNarrow->size().width());
    EXPECT_EQ(80, pSecond->size().width());
}

TEST(GuiGridLayoutTests, Span_DownTheRowsTakesTheHeightsAndTheSpacing)
{
    GuiTest::Root root(Gui::Box(0, 0, 500, 500));
    GuiGridLayout layout(0, 6);

    GuiDisplayable* pTall = itemOfSize(&root, Gui::Size(20, 10));
    layout.add(itemOfSize(&root, Gui::Size(30, 10)), 0, 1);
    layout.add(itemOfSize(&root, Gui::Size(30, 20)), 1, 1);
    layout.add(pTall, 0, 0, 2, 1);

    layout.setGeometry(Gui::Box(Gui::Coord(0, 0), layout.sizeHint()));

    // Rows of 10 and 20 with six between them.
    EXPECT_EQ(36, pTall->size().height());
}

TEST(GuiGridLayoutTests, Span_CountsTowardsTheRowsAndColumnsItReaches)
{
    GuiTest::Root root(Gui::Box(0, 0, 500, 500));
    GuiGridLayout layout;

    layout.add(itemOfSize(&root, Gui::Size(30, 10)), 0, 0, 2, 3);

    EXPECT_EQ(2u, layout.rowCount());
    EXPECT_EQ(3u, layout.columnCount());
}

TEST(GuiGridLayoutTests, Span_DownTheRowsHasNoOneRowsBaselineToSitOn)
{
    GuiTest::Root root(Gui::Box(0, 0, 500, 500));
    GuiGridLayout layout;

    auto* pSpanning = new TextItem(&root, Gui::Size(30, 20), 18);
    auto* pNeighbour = new TextItem(&root, Gui::Size(30, 20), 5);

    layout.add(pSpanning, 0, 0, 2, 1, Gui::AlignBaseline);
    layout.add(pNeighbour, 0, 1, Gui::AlignBaseline);

    layout.setGeometry(Gui::Box(Gui::Coord(0, 0), layout.sizeHint()));

    // It neither sets the row's line nor is moved onto it, so the deeper of the two
    // does not push its neighbour down and both start where their rows do.
    EXPECT_EQ(0, pSpanning->relativeBoundary().minCorner().y());
    EXPECT_EQ(0, pNeighbour->relativeBoundary().minCorner().y());
}
