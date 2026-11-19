#include "machgui/ui/PopupHost.hpp"

#include "machgui/AutoDeleteDisplayable.hpp"

#include "gui/Displayable.hpp"

#include <utility>

namespace MachGui
{

PopupHost::PopupHost(GuiDisplayable& parent)
    : parent_(parent)
{
}

GuiDisplayable& PopupHost::parent() const
{
    return parent_;
}

void PopupHost::attach(MachGuiAutoDeleteDisplayable& popup)
{
    dismiss();
    active_ = &popup;
}

void PopupHost::detach(const MachGuiAutoDeleteDisplayable& popup)
{
    if (active_ == &popup)
        active_ = nullptr;

    if (closed_ == &popup)
        closed_ = nullptr;

    parent_.changed();
}

void PopupHost::close(MachGuiAutoDeleteDisplayable& popup)
{
    if (active_ != &popup)
        return;

    discardClosedPopup();
    closed_ = std::exchange(active_, nullptr);
    parent_.changed();
}

void PopupHost::discardClosedPopup()
{
    delete std::exchange(closed_, nullptr);
}

void PopupHost::dismiss()
{
    delete std::exchange(active_, nullptr);
}

void PopupHost::update()
{
    if (!active_)
        return;

    if (!active_->containsMousePointer())
        dismiss();
    else
        active_->update();
}

} // namespace MachGui
