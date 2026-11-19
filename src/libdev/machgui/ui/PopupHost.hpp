#pragma once

class GuiDisplayable;
class MachGuiAutoDeleteDisplayable;

namespace MachGui
{

class PopupHost
{
public:
    explicit PopupHost(GuiDisplayable& parent);
    PopupHost(const PopupHost&) = delete;
    PopupHost& operator=(const PopupHost&) = delete;

    GuiDisplayable& parent() const;

    void attach(MachGuiAutoDeleteDisplayable& popup);
    void detach(const MachGuiAutoDeleteDisplayable& popup);
    void close(MachGuiAutoDeleteDisplayable& popup);
    void discardClosedPopup();
    void dismiss();
    void update();

private:
    GuiDisplayable& parent_;
    MachGuiAutoDeleteDisplayable* active_{};
    MachGuiAutoDeleteDisplayable* closed_{};
};

} // namespace MachGui
