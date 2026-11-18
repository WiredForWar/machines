/*
 * S C R O L I S T . C P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

#include "gui/ScrollableList.hpp"

#include "gui/Event.hpp"
#include "gui/ListObserver.hpp"

#include <algorithm>

GuiSimpleScrollableList::GuiSimpleScrollableList(
    GuiDisplayable* pParent,
    const Gui::Box& box,
    size_t horizontalSpacing,
    size_t verticalSpacing,
    size_t scrollInc)
    : GuiDisplayable(pParent, box)
    , scrollInc_(scrollInc)
    , horizontalSpacing_(horizontalSpacing)
    , verticalSpacing_(verticalSpacing)
{
    PRE(horizontalSpacing > 0);
    PRE(verticalSpacing > 0);
    PRE(scrollInc > 0);

    observers_.reserve(64);
    updateCapacity();

    TEST_INVARIANT;
}

GuiSimpleScrollableList::~GuiSimpleScrollableList()
{
    TEST_INVARIANT;

    // If there are any observers still attached then tell them I am being deleted. It
    // is their responsibility to make sure they don't call an invalid list.
    for (GuiListObserver *observer : observers_)
        observer->listDeleted();
}

void GuiSimpleScrollableList::CLASS_INVARIANT
{
    INVARIANT(this != nullptr);
}

std::ostream& operator<<(std::ostream& o, const GuiSimpleScrollableList& t)
{
    o << "GuiSimpleScrollableList " << static_cast<const void*>(&t) << " start" << std::endl;
    o << "GuiSimpleScrollableList " << static_cast<const void*>(&t) << " end" << std::endl;

    return o;
}

bool GuiSimpleScrollableList::canScrollFoward() const
{
    return canScrollFoward_;
}

bool GuiSimpleScrollableList::canScrollBackward() const
{
    return canScrollBackward_;
}

bool GuiSimpleScrollableList::canScroll() const
{
    return (canScrollFoward_ || canScrollBackward_);
}

void GuiSimpleScrollableList::scrollFoward()
{
    PRE(canScrollFoward());

    scrollOffset_ += scrollIncrement();

    childrenUpdated();
}

void GuiSimpleScrollableList::scrollBackward()
{
    PRE(canScrollBackward());

    if (scrollOffset_ != 0)
        scrollOffset_ -= scrollIncrement();

    childrenUpdated();
}

void GuiSimpleScrollableList::scrollTo(size_t scrollPos)
{
    PRE(canScroll());
    PRE(scrollPos < numListItems());

    scrollOffset_ = scrollPos;

    childrenUpdated();
}

void GuiSimpleScrollableList::doResized()
{
    updateCapacity();
    childrenUpdated();
}

void GuiSimpleScrollableList::updateCapacity()
{
    // A slot counts if its origin is inside the viewport, including a partial row or column.
    const auto slotsAlong = [](std::size_t extent, std::size_t spacing) {
        return extent / spacing + (extent % spacing != 0);
    };
    columns_ = slotsAlong(width(), horizontalSpacing_);
    numPositions_ = columns_ * slotsAlong(height(), verticalSpacing_);
}

Gui::Coord GuiSimpleScrollableList::slotPosition(std::size_t slot) const
{
    return Gui::Coord((slot % columns_) * horizontalSpacing_, (slot / columns_) * verticalSpacing_);
}

void GuiSimpleScrollableList::updateInfo()
{
    const auto numChildren = children().size();
    if (numPositions_ == 0)
    {
        // Keep the anchor for when the viewport becomes visible again.
        scrollOffset_ = std::min(scrollOffset_, numChildren);
        canScrollFoward_ = false;
        canScrollBackward_ = false;
        return;
    }

    const auto step = scrollIncrement();
    const auto overflow = numChildren > numPositions_ ? numChildren - numPositions_ : 0;
    scrollOffset_ = std::min(scrollOffset_, overflow + step - 1);
    scrollOffset_ -= scrollOffset_ % step;

    canScrollBackward_ = (scrollOffset_ != 0);
    canScrollFoward_ = numChildren - scrollOffset_ > numPositions_;
}

void GuiSimpleScrollableList::childrenUpdated()
{
    updateInfo();

    std::size_t index = 0;
    for (GuiDisplayable* child : children())
    {
        const bool visible = index >= scrollOffset_ && index - scrollOffset_ < numPositions_;
        child->setVisible(visible);
        if (visible)
            positionChildRelative(child, slotPosition(index - scrollOffset_));
        ++index;
    }

    // Tell any observers that I have changed.
    notifyObservers();

    changed();
}

void GuiSimpleScrollableList::childAdded()
{
    updateInfo();

    const auto itemsAfterOffset = children().size() - scrollOffset_;
    if (itemsAfterOffset > 0 && itemsAfterOffset <= numPositions_)
        positionChildRelative(children().back(), slotPosition(itemsAfterOffset - 1));
    else
        children().back()->setVisible(false);

    // Tell any observers that I have changed.
    notifyObservers();
}

void GuiSimpleScrollableList::doDisplay()
{
}

size_t GuiSimpleScrollableList::scrollIncrement() const
{
    return std::min(scrollInc_, numPositions_);
}

size_t GuiSimpleScrollableList::scrollOffset() const
{
    return scrollOffset_;
}

size_t GuiSimpleScrollableList::visiblePositions() const
{
    return numPositions_;
}

size_t GuiSimpleScrollableList::numListItems() const
{
    return children().size();
}

void GuiSimpleScrollableList::notifyMe(GuiListObserver* pObserver)
{
    observers_.push_back(pObserver);
}

void GuiSimpleScrollableList::dontNotifyMe(GuiListObserver* pObserver)
{
    ctl_pvector<GuiListObserver>::iterator iter = std::find(observers_.begin(), observers_.end(), pObserver);

    ASSERT(iter != observers_.end(), "couldn't find pObserver in observers_ list");

    observers_.erase(iter);
}

void GuiSimpleScrollableList::notifyObservers()
{
    for (GuiListObserver *observer : observers_)
        observer->listUpdated();
}

void GuiSimpleScrollableList::doHandleMouseScrollEvent(GuiMouseEvent* event)
{
    switch (event->scrollDirection())
    {
        case Gui::ScrollState::NO_SCROLL:
            break;

        case Gui::ScrollState::SCROLL_UP:
            if (canScrollBackward())
            {
                scrollBackward();
                event->accept();
            }
            break;
        case Gui::ScrollState::SCROLL_DOWN:
            if (canScrollFoward())
            {
                scrollFoward();
                event->accept();
            }
            break;
    }
}

// Scroll to the end of the list
void GuiSimpleScrollableList::scrollToEnd()
{
    while (canScrollFoward())
        scrollFoward();
}

// Scroll to the beginning of the list
void GuiSimpleScrollableList::scrollToBegin()
{
    while (canScrollBackward())
        scrollBackward();
}
