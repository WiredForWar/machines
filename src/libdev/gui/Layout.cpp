#include "gui/Layout.hpp"

#include "gui/Displayable.hpp"

#include <algorithm>

//////////////////////////////////////////////////////////////////////

GuiLayout::GuiLayout() = default;

GuiLayout::~GuiLayout() = default;

//////////////////////////////////////////////////////////////////////

GuiBoxLayout::GuiBoxLayout(Direction direction, std::size_t spacing)
    : direction_(direction)
    , spacing_(spacing)
{
}

GuiBoxLayout::~GuiBoxLayout() = default;

GuiBoxLayout::Direction GuiBoxLayout::direction() const
{
    return direction_;
}

std::size_t GuiBoxLayout::spacing() const
{
    return spacing_;
}

void GuiBoxLayout::setSpacing(std::size_t spacing)
{
    spacing_ = spacing;
}

void GuiBoxLayout::add(GuiDisplayable* pDisplayable)
{
    PRE(pDisplayable != nullptr);

    entries_.push_back(Entry{ .pDisplayable = pDisplayable });
}

void GuiBoxLayout::add(std::unique_ptr<GuiLayout> pLayout)
{
    PRE(pLayout != nullptr);

    entries_.push_back(Entry{ .pLayout = std::move(pLayout) });
}

void GuiBoxLayout::addSpacing(std::size_t length)
{
    entries_.push_back(Entry{ .length = length });
}

std::size_t GuiBoxLayout::count() const
{
    return entries_.size();
}

//////////////////////////////////////////////////////////////////////

MATHEX_SCALAR GuiBoxLayout::along(const Gui::Size& size) const
{
    return direction_ == Direction::VERTICAL ? size.height() : size.width();
}

MATHEX_SCALAR GuiBoxLayout::across(const Gui::Size& size) const
{
    return direction_ == Direction::VERTICAL ? size.width() : size.height();
}

Gui::Size GuiBoxLayout::sized(MATHEX_SCALAR alongExtent, MATHEX_SCALAR acrossExtent) const
{
    if (direction_ == Direction::VERTICAL)
        return Gui::Size(acrossExtent, alongExtent);

    return Gui::Size(alongExtent, acrossExtent);
}

// static
Gui::Size GuiBoxLayout::entrySize(const Entry& entry, Wanted wanted)
{
    if (entry.pDisplayable)
    {
        return wanted == Wanted::MINIMUM ? entry.pDisplayable->minimumSizeHint() : entry.pDisplayable->sizeHint();
    }

    if (entry.pLayout)
    {
        return wanted == Wanted::MINIMUM ? entry.pLayout->minimumSizeHint() : entry.pLayout->sizeHint();
    }

    // A gap takes no room across the layout.
    return Gui::Size(entry.length, entry.length);
}

Gui::Size GuiBoxLayout::totalSize(Wanted wanted) const
{
    MATHEX_SCALAR alongExtent = 0;
    MATHEX_SCALAR acrossExtent = 0;

    for (const Entry& entry : entries_)
    {
        const Gui::Size size = entrySize(entry, wanted);

        alongExtent += along(size);

        // A gap does not widen the layout.
        if (entry.pDisplayable || entry.pLayout)
            acrossExtent = std::max(acrossExtent, across(size));
    }

    if (entries_.size() > 1)
        alongExtent += spacing_ * (entries_.size() - 1);

    return sized(alongExtent, acrossExtent);
}

Gui::Size GuiBoxLayout::sizeHint() const
{
    return totalSize(Wanted::PREFERRED);
}

Gui::Size GuiBoxLayout::minimumSizeHint() const
{
    return totalSize(Wanted::MINIMUM);
}

void GuiBoxLayout::setGeometry(const Gui::Box& box)
{
    const MATHEX_SCALAR acrossExtent = across(box.size());
    MATHEX_SCALAR offset = 0;

    for (const Entry& entry : entries_)
    {
        const MATHEX_SCALAR alongExtent = along(entrySize(entry, Wanted::PREFERRED));

        if (entry.pDisplayable || entry.pLayout)
        {
            Gui::Coord topLeft = box.minCorner();
            if (direction_ == Direction::VERTICAL)
                topLeft.y(topLeft.y() + offset);
            else
                topLeft.x(topLeft.x() + offset);

            const Gui::Box entryBox(topLeft, sized(alongExtent, acrossExtent));

            if (entry.pDisplayable)
                entry.pDisplayable->setRelativeBoundary(entryBox);
            else
                entry.pLayout->setGeometry(entryBox);
        }

        offset += alongExtent + spacing_;
    }
}

//////////////////////////////////////////////////////////////////////

GuiGridLayout::GuiGridLayout(std::size_t horizontalSpacing, std::size_t verticalSpacing)
    : horizontalSpacing_(horizontalSpacing)
    , verticalSpacing_(verticalSpacing)
{
}

GuiGridLayout::~GuiGridLayout() = default;

std::size_t GuiGridLayout::horizontalSpacing() const
{
    return horizontalSpacing_;
}

std::size_t GuiGridLayout::verticalSpacing() const
{
    return verticalSpacing_;
}

void GuiGridLayout::add(GuiDisplayable* pDisplayable, std::size_t row, std::size_t column, Gui::Alignment alignment)
{
    PRE(pDisplayable != nullptr);

    cells_.push_back({
        .pDisplayable = pDisplayable,
        .row = row,
        .column = column,
        .alignment = alignment,
    });
}

void GuiGridLayout::add(
    GuiDisplayable* pDisplayable,
    std::size_t row,
    std::size_t column,
    std::size_t rowSpan,
    std::size_t columnSpan,
    Gui::Alignment alignment)
{
    PRE(pDisplayable != nullptr);
    PRE(rowSpan != 0);
    PRE(columnSpan != 0);

    cells_.push_back({
        .pDisplayable = pDisplayable,
        .row = row,
        .column = column,
        .rowSpan = rowSpan,
        .columnSpan = columnSpan,
        .alignment = alignment,
    });
}

void GuiGridLayout::add(std::unique_ptr<GuiLayout> pLayout, std::size_t row, std::size_t column)
{
    PRE(pLayout != nullptr);

    cells_.push_back({
        .pLayout = std::move(pLayout),
        .row = row,
        .column = column,
    });
}

void GuiGridLayout::setRowMinimumHeight(std::size_t row, std::size_t height)
{
    if (rowMinimums_.size() <= row)
        rowMinimums_.resize(row + 1);

    rowMinimums_[row] = height;
}

void GuiGridLayout::setColumnMinimumWidth(std::size_t column, std::size_t width)
{
    if (columnMinimums_.size() <= column)
        columnMinimums_.resize(column + 1);

    columnMinimums_[column] = width;
}

void GuiGridLayout::setColumnStretch(std::size_t column, std::size_t stretch)
{
    if (columnStretches_.size() <= column)
        columnStretches_.resize(column + 1);

    columnStretches_[column] = stretch;
}

GuiGridLayout::Extents GuiGridLayout::stretchedColumnWidths(MATHEX_SCALAR width) const
{
    Extents widths = columnWidths(Wanted::PREFERRED);

    std::size_t totalStretch = 0;
    for (std::size_t stretch : columnStretches_)
        totalStretch += stretch;

    if (totalStretch == 0 || widths.empty())
        return widths;

    MATHEX_SCALAR wanted = 0;
    for (MATHEX_SCALAR columnWidth : widths)
        wanted += columnWidth;

    wanted += horizontalSpacing_ * (widths.size() - 1);

    const MATHEX_SCALAR spare = width - wanted;
    if (spare <= 0)
        return widths;

    // Whole pixels, since half a column of one is not a place anything can be drawn.
    // Whatever does not divide goes to the last column that stretches.
    std::size_t lastStretching = 0;
    for (std::size_t column = 0; column != columnStretches_.size(); ++column)
    {
        if (columnStretches_[column] != 0)
            lastStretching = column;
    }

    MATHEX_SCALAR shared = 0;
    for (std::size_t column = 0; column != columnStretches_.size(); ++column)
    {
        const std::size_t stretch = columnStretches_[column];
        if (stretch == 0)
            continue;

        const MATHEX_SCALAR share = (column == lastStretching)
            ? spare - shared
            : std::floor((spare * stretch) / totalStretch);

        widths[column] += share;
        shared += share;
    }

    return widths;
}

std::size_t GuiGridLayout::rowCount() const
{
    std::size_t count = rowMinimums_.size();
    for (const Cell& cell : cells_)
        count = std::max(count, cell.row + cell.rowSpan);

    return count;
}

std::size_t GuiGridLayout::columnCount() const
{
    std::size_t count = std::max(columnMinimums_.size(), columnStretches_.size());
    for (const Cell& cell : cells_)
        count = std::max(count, cell.column + cell.columnSpan);

    return count;
}

Gui::Size GuiGridLayout::cellSize(const Cell& cell, Wanted wanted)
{
    if (cell.pDisplayable)
    {
        return wanted == Wanted::MINIMUM ? cell.pDisplayable->minimumSizeHint() : cell.pDisplayable->sizeHint();
    }

    return wanted == Wanted::MINIMUM ? cell.pLayout->minimumSizeHint() : cell.pLayout->sizeHint();
}

MATHEX_SCALAR GuiGridLayout::spannedExtent(
    const Extents& extents,
    std::size_t first,
    std::size_t count,
    std::size_t spacing)
{
    MATHEX_SCALAR total = spacing * (count - 1);
    for (std::size_t index = first; index != first + count; ++index)
        total += extents[index];

    return total;
}

GuiGridLayout::Extents GuiGridLayout::columnWidths(Wanted wanted) const
{
    Extents widths(columnCount(), 0);

    for (std::size_t column = 0; column != columnMinimums_.size(); ++column)
        widths[column] = columnMinimums_[column];

    for (const Cell& cell : cells_)
    {
        if (cell.columnSpan == 1)
            widths[cell.column] = std::max(widths[cell.column], cellSize(cell, wanted).width());
    }

    // Every column is now as wide as what sits in it alone, which is all a spanning
    // cell needs to know to say whether it still wants more.
    for (const Cell& cell : cells_)
    {
        if (cell.columnSpan == 1)
            continue;

        const MATHEX_SCALAR have = spannedExtent(widths, cell.column, cell.columnSpan, horizontalSpacing_);
        const MATHEX_SCALAR wants = cellSize(cell, wanted).width();

        if (wants > have)
            widths[cell.column + cell.columnSpan - 1] += wants - have;
    }

    return widths;
}

GuiGridLayout::Extents GuiGridLayout::rowHeights(Wanted wanted) const
{
    Extents heights(rowCount(), 0);

    for (std::size_t row = 0; row != rowMinimums_.size(); ++row)
        heights[row] = rowMinimums_[row];

    for (const Cell& cell : cells_)
    {
        if (cell.rowSpan == 1)
            heights[cell.row] = std::max(heights[cell.row], cellSize(cell, wanted).height());
    }

    for (const Cell& cell : cells_)
    {
        if (cell.rowSpan == 1)
            continue;

        const MATHEX_SCALAR have = spannedExtent(heights, cell.row, cell.rowSpan, verticalSpacing_);
        const MATHEX_SCALAR wants = cellSize(cell, wanted).height();

        if (wants > have)
            heights[cell.row + cell.rowSpan - 1] += wants - have;
    }

    return heights;
}

Gui::Size GuiGridLayout::totalSize(Wanted wanted) const
{
    const Extents widths = columnWidths(wanted);
    const Extents heights = rowHeights(wanted);

    MATHEX_SCALAR width = 0;
    for (MATHEX_SCALAR columnWidth : widths)
        width += columnWidth;

    MATHEX_SCALAR height = 0;
    for (MATHEX_SCALAR rowHeight : heights)
        height += rowHeight;

    if (widths.size() > 1)
        width += horizontalSpacing_ * (widths.size() - 1);

    if (heights.size() > 1)
        height += verticalSpacing_ * (heights.size() - 1);

    return Gui::Size(width, height);
}

Gui::Size GuiGridLayout::sizeHint() const
{
    return totalSize(Wanted::PREFERRED);
}

Gui::Size GuiGridLayout::minimumSizeHint() const
{
    return totalSize(Wanted::MINIMUM);
}

Gui::Box GuiGridLayout::placeInCell(const Gui::Box& cellBox, const Gui::Size& wanted, Gui::Alignment alignment)
{
    MATHEX_SCALAR x = cellBox.minCorner().x();
    MATHEX_SCALAR width = cellBox.size().width();

    if (alignment & Gui::AlignHorizontal_Mask)
    {
        width = std::min(wanted.width(), width);

        if (alignment & Gui::AlignRight)
            x += cellBox.size().width() - width;
        else if (alignment & Gui::AlignHCenter)
            x += (cellBox.size().width() - width) / 2;
    }

    MATHEX_SCALAR y = cellBox.minCorner().y();
    MATHEX_SCALAR height = cellBox.size().height();

    if (alignment & Gui::AlignVertical_Mask)
    {
        height = std::min(wanted.height(), height);

        if (alignment & Gui::AlignBottom)
            y += cellBox.size().height() - height;
        else if (alignment & Gui::AlignVCenter)
            y += (cellBox.size().height() - height) / 2;
    }

    return Gui::Box(Gui::Coord(x, y), Gui::Size(width, height));
}

void GuiGridLayout::setGeometry(const Gui::Box& box)
{
    const Extents widths = stretchedColumnWidths(box.size().width());
    const Extents heights = rowHeights(Wanted::PREFERRED);

    Extents columnOffsets(widths.size(), 0);
    MATHEX_SCALAR offset = 0;
    for (std::size_t column = 0; column != widths.size(); ++column)
    {
        columnOffsets[column] = offset;
        offset += widths[column] + horizontalSpacing_;
    }

    Extents rowOffsets(heights.size(), 0);
    offset = 0;
    for (std::size_t row = 0; row != heights.size(); ++row)
    {
        rowOffsets[row] = offset;
        offset += heights[row] + verticalSpacing_;
    }

    const Extents baselines = rowBaselines(heights);

    for (const Cell& cell : cells_)
    {
        const Gui::Coord topLeft(
            box.minCorner().x() + columnOffsets[cell.column],
            box.minCorner().y() + rowOffsets[cell.row]);
        const Gui::Box cellBox(
            topLeft,
            Gui::Size(
                spannedExtent(widths, cell.column, cell.columnSpan, horizontalSpacing_),
                spannedExtent(heights, cell.row, cell.rowSpan, verticalSpacing_)));

        if (cell.pDisplayable)
        {
            Gui::Box placed = placeInCell(cellBox, cellSize(cell, Wanted::PREFERRED), cell.alignment);
            const int own = cellBaseline(cell, placed.size().height());

            if (baselines[cell.row] >= 0 && own >= 0)
            {
                // Drop it by however much shallower its own line is than the row's,
                // which puts its text on the row's line without moving it within its
                // own box.
                placed = Gui::Box(
                    Gui::Coord(placed.minCorner().x(), cellBox.minCorner().y() + baselines[cell.row] - own),
                    placed.size());
            }

            cell.pDisplayable->setRelativeBoundary(placed);
        }
        else
        {
            cell.pLayout->setGeometry(cellBox);
        }
    }
}

int GuiGridLayout::cellBaseline(const Cell& cell, MATHEX_SCALAR height)
{
    // A cell standing in more than one row has no one row's line to sit on.
    if (! cell.pDisplayable || cell.rowSpan != 1 || ! (cell.alignment & Gui::AlignBaseline))
        return -1;

    return cell.pDisplayable->baselineAt(height);
}

GuiGridLayout::Extents GuiGridLayout::rowBaselines(const Extents& heights) const
{
    // A row puts everything that asked on the deepest line any of them wanted, so
    // that the one needing the most room above its text still has it.
    Extents baselines(heights.size(), -1);

    for (const Cell& cell : cells_)
    {
        const Gui::Size wanted = cellSize(cell, Wanted::PREFERRED);
        const MATHEX_SCALAR height
            = (cell.alignment & Gui::AlignVertical_Mask) ? std::min(wanted.height(), heights[cell.row]) : heights[cell.row];

        baselines[cell.row] = std::max<MATHEX_SCALAR>(baselines[cell.row], cellBaseline(cell, height));
    }

    return baselines;
}
