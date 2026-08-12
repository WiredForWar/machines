#include "gui/Container.hpp"

#include "gui/Layout.hpp"

GuiContainer::GuiContainer(GuiDisplayable* pParent, const Gui::Box& box, Layer layer)
    : GuiDisplayable(pParent, box, layer)
{
}

GuiContainer::~GuiContainer() = default;

void GuiContainer::setLayout(std::unique_ptr<GuiLayout> pLayout)
{
    PRE(pLayout != nullptr);

    pLayout_ = std::move(pLayout);
    applyLayout();

    POST(hasLayout());
}

bool GuiContainer::hasLayout() const
{
    return pLayout_ != nullptr;
}

Gui::Size GuiContainer::sizeHint() const
{
    if (pLayout_)
        return pLayout_->sizeHint();

    return GuiDisplayable::sizeHint();
}

Gui::Size GuiContainer::minimumSizeHint() const
{
    if (pLayout_)
        return pLayout_->minimumSizeHint();

    return GuiDisplayable::minimumSizeHint();
}

void GuiContainer::doDisplay()
{
}

void GuiContainer::doResized()
{
    applyLayout();
}

void GuiContainer::applyLayout()
{
    if (pLayout_)
    {
        // Children are placed against this one, so the layout works from its corner.
        pLayout_->setGeometry(Gui::Box(Gui::Coord{}, size()));
    }
}
