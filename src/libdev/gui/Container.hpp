#pragma once

#include "gui/Displayable.hpp"

#include <memory>

class GuiLayout;

// A displayable with nothing of its own to draw, whose children are placed by a
// layout rather than one by one at the point they are built.
//
// The layout is applied when it is given and again whenever this displayable is
// resized, so the arrangement follows the space it has. Children still belong to
// this displayable and are destroyed with it; the layout only says where they go.
class GuiContainer : public GuiDisplayable
{
public:
    GuiContainer(GuiDisplayable* pParent, const Gui::Box& box, Layer layer = LAYER1);
    ~GuiContainer() override;

    // Hands the placing of the children to pLayout, dropping whatever was placing
    // them before, and places them once now.
    void setLayout(std::unique_ptr<GuiLayout> pLayout);
    // PRE( pLayout != nullptr );
    // POST( hasLayout() );

    bool hasLayout() const;

    // What the layout asks for, or the size this was built with while there is no
    // layout to ask.
    Gui::Size sizeHint() const override;
    Gui::Size minimumSizeHint() const override;

protected:
    void doDisplay() override;
    void doResized() override;

private:
    GuiContainer(const GuiContainer&) = delete;
    bool operator==(const GuiContainer&) const = delete;
    GuiContainer& operator=(const GuiContainer&) = delete;

    void applyLayout();

    std::unique_ptr<GuiLayout> pLayout_{};
};
