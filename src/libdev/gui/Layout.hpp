#ifndef _GUI_LAYOUT_HPP
#define _GUI_LAYOUT_HPP

#include "ctl/Vector.hpp"
#include "gui/gui.hpp"

#include <memory>

class GuiDisplayable;

//////////////////////////////////////////////////////////////////////

// Decides where the contents of a box go.
//
// A layout never owns a displayable. A displayable belongs to its parent and is
// destroyed with it; a layout only says where it sits, so the same displayable
// may be built, placed and destroyed without the layout being involved.

class GuiLayout
// cannonical form revoked
{
public:
    virtual ~GuiLayout();

    // The size the contents would like, and the smallest they fit in.
    virtual Gui::Size sizeHint() const = 0;
    virtual Gui::Size minimumSizeHint() const = 0;

    // Place the contents within box, given in the coordinates the contents are
    // placed in, which is to say relative to their parent.
    virtual void setGeometry(const Gui::Box& box) = 0;

protected:
    GuiLayout();

private:
    GuiLayout(const GuiLayout&) = delete;
    bool operator==(const GuiLayout&) const = delete;
    GuiLayout& operator=(const GuiLayout&) = delete;
};

//////////////////////////////////////////////////////////////////////

// Lays its contents out in one line, either down or across, each one filling the
// box in the other direction. Consecutive entries are separated by the spacing.

class GuiBoxLayout : public GuiLayout
// cannonical form revoked
{
public:
    enum class Direction
    {
        VERTICAL,
        HORIZONTAL,
    };

    explicit GuiBoxLayout(Direction direction, std::size_t spacing = 0);
    ~GuiBoxLayout() override;

    Direction direction() const;

    std::size_t spacing() const;
    void setSpacing(std::size_t spacing);

    // The displayable keeps belonging to its parent. It must outlive this layout,
    // or be dropped from it first.
    void add(GuiDisplayable* pDisplayable);
    // PRE( pDisplayable != nullptr );

    void add(std::unique_ptr<GuiLayout> pLayout);
    // PRE( pLayout != nullptr );

    // A gap of its own, on top of the spacing on either side of it.
    void addSpacing(std::size_t length);

    std::size_t count() const;

    Gui::Size sizeHint() const override;
    Gui::Size minimumSizeHint() const override;
    void setGeometry(const Gui::Box& box) override;

private:
    GuiBoxLayout(const GuiBoxLayout&) = delete;
    bool operator==(const GuiBoxLayout&) const = delete;
    GuiBoxLayout& operator=(const GuiBoxLayout&) = delete;

    // Exactly one of the three says what the entry is.
    struct Entry
    {
        GuiDisplayable* pDisplayable{};
        std::unique_ptr<GuiLayout> pLayout{};
        std::size_t length{};
    };

    using Entries = std::vector<Entry>;

    enum class Wanted
    {
        PREFERRED,
        MINIMUM,
    };

    static Gui::Size entrySize(const Entry& entry, Wanted wanted);
    Gui::Size totalSize(Wanted wanted) const;

    // The extent of size along and across this layout's direction.
    MATHEX_SCALAR along(const Gui::Size& size) const;
    MATHEX_SCALAR across(const Gui::Size& size) const;
    Gui::Size sized(MATHEX_SCALAR alongExtent, MATHEX_SCALAR acrossExtent) const;

    Direction direction_{};
    std::size_t spacing_{};
    Entries entries_{};
};

//////////////////////////////////////////////////////////////////////

// Lays its contents out in rows and columns. A column is as wide as the widest
// thing in it and a row as tall as the tallest, so what lines up across one row
// lines up down every other. Consecutive rows and columns are separated by the
// spacing.

class GuiGridLayout : public GuiLayout
// cannonical form revoked
{
public:
    explicit GuiGridLayout(std::size_t horizontalSpacing = 0, std::size_t verticalSpacing = 0);
    ~GuiGridLayout() override;

    std::size_t horizontalSpacing() const;
    std::size_t verticalSpacing() const;

    // Puts the displayable in one cell. Given no alignment it fills the cell; a
    // flag on an axis keeps its own extent on that axis and puts it where the flag
    // says, so Gui::AlignTop keeps a control's height and still fills the column.
    //
    // The displayable keeps belonging to its parent. It must outlive this layout,
    // or be dropped from it first.
    void add(GuiDisplayable* pDisplayable, std::size_t row, std::size_t column, Gui::Alignment alignment = {});
    // PRE( pDisplayable != nullptr );

    // Puts the displayable across several cells. It asks nothing of any single row or
    // column it spans, only of what they come to between them, so a heading written
    // across a grid does not decide how wide its first column is.
    void add(
        GuiDisplayable* pDisplayable,
        std::size_t row,
        std::size_t column,
        std::size_t rowSpan,
        std::size_t columnSpan,
        Gui::Alignment alignment = {});
    // PRE( pDisplayable != nullptr );
    // PRE( rowSpan != 0 );
    // PRE( columnSpan != 0 );

    void add(std::unique_ptr<GuiLayout> pLayout, std::size_t row, std::size_t column);
    // PRE( pLayout != nullptr );

    // A floor for a row or a column, for a grid whose spacing should not follow
    // whatever happens to have been put in it.
    void setRowMinimumHeight(std::size_t row, std::size_t height);
    void setColumnMinimumWidth(std::size_t column, std::size_t width);

    // How the room left over once every column has what it needs is shared out.
    // Columns with a stretch divide it between them in proportion; the rest keep to
    // their width. Nothing stretches unless told to, so a grid given exactly its
    // preferred size lays out the same either way.
    void setColumnStretch(std::size_t column, std::size_t stretch);

    std::size_t rowCount() const;
    std::size_t columnCount() const;

    Gui::Size sizeHint() const override;
    Gui::Size minimumSizeHint() const override;
    void setGeometry(const Gui::Box& box) override;

private:
    GuiGridLayout(const GuiGridLayout&) = delete;
    bool operator==(const GuiGridLayout&) const = delete;
    GuiGridLayout& operator=(const GuiGridLayout&) = delete;

    // Exactly one of the two says what the cell holds.
    struct Cell
    {
        GuiDisplayable* pDisplayable{};
        std::unique_ptr<GuiLayout> pLayout{};
        std::size_t row{};
        std::size_t column{};
        std::size_t rowSpan{1};
        std::size_t columnSpan{1};
        Gui::Alignment alignment{};
    };

    using Cells = std::vector<Cell>;
    using Extents = std::vector<MATHEX_SCALAR>;

    enum class Wanted
    {
        PREFERRED,
        MINIMUM,
    };

    static Gui::Size cellSize(const Cell& cell, Wanted wanted);

    // What count consecutive extents come to, spacing included, starting at first.
    static MATHEX_SCALAR
    spannedExtent(const Extents& extents, std::size_t first, std::size_t count, std::size_t spacing);

    Extents columnWidths(Wanted wanted) const;

    // The column widths once the room left over in a box of the given width has been
    // shared out between the columns that stretch.
    Extents stretchedColumnWidths(MATHEX_SCALAR width) const;
    Extents rowHeights(Wanted wanted) const;
    Gui::Size totalSize(Wanted wanted) const;

    // Where in cellBox something of the given size goes, once the alignment has
    // had its say on each axis.
    static Gui::Box placeInCell(const Gui::Box& cellBox, const Gui::Size& wanted, Gui::Alignment alignment);

    // How far down the cell the text in it sits, or -1 for a cell with no text to
    // line up or one that did not ask to be lined up.
    static int cellBaseline(const Cell& cell, MATHEX_SCALAR height);

    // The line each row puts its text on, or -1 for a row nothing asked about.
    Extents rowBaselines(const Extents& heights) const;

    std::size_t horizontalSpacing_{};
    std::size_t verticalSpacing_{};
    Cells cells_{};
    std::vector<std::size_t> rowMinimums_{};
    std::vector<std::size_t> columnMinimums_{};
    std::vector<std::size_t> columnStretches_{};
};

//////////////////////////////////////////////////////////////////////

#endif // #ifndef _GUI_LAYOUT_HPP
