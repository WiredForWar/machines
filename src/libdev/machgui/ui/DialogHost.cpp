#include "machgui/ui/DialogHost.hpp"

#include "machgui/MessageBox.hpp"

#include "gui/Manager.hpp"
#include "gui/Root.hpp"

#include <utility>

namespace MachGui
{

DialogHost::DialogHost(GuiRoot& parent)
    : parent_(parent)
{
}

DialogHost::~DialogHost()
{
    dismiss();
}

void DialogHost::notice(uint stringId)
{
    notice(stringId, Actions{});
}

void DialogHost::notice(uint stringId, Actions actions)
{
    show(GuiResourceString(stringId).asString(), std::move(actions), false, false);
}

void DialogHost::notice(uint stringId, const GuiStrings& replacements)
{
    show(Gui::formatResourceString(stringId, replacements), {}, false, false);
}

void DialogHost::confirm(uint stringId, Actions actions, bool yesNo)
{
    show(GuiResourceString(stringId).asString(), std::move(actions), true, yesNo);
}

void DialogHost::confirm(uint stringId, Actions actions, const GuiStrings& replacements)
{
    show(Gui::formatResourceString(stringId, replacements), std::move(actions), true, false);
}

bool DialogHost::isOpen() const
{
    return static_cast<bool>(dialog_);
}

void DialogHost::update()
{
    if (dialog_)
        dialog_->update();
}

void DialogHost::respond(bool accepted)
{
    if (!dialog_)
        return;

    GuiManager& manager = GuiManager::instance();
    if (savedCharFocus_)
        manager.charFocus(std::exchange(savedCharFocus_, nullptr));

    const std::size_t generation = generation_;
    const std::function<bool()> action = accepted ? actions_.onOk : actions_.onCancel;
    const bool close = !action || action();
    if (!dialog_ || generation != generation_)
        return;

    if (close)
        dismiss();
    else
    {
        savedCharFocus_ = manager.charFocusExists() ? &manager.charFocus() : nullptr;
        manager.removeCharFocus();
    }
}

void DialogHost::dismiss()
{
    if (!dialog_)
        return;

    dialog_.reset();
    if (savedCharFocus_)
        GuiManager::instance().charFocus(std::exchange(savedCharFocus_, nullptr));
    suppressMenuFocus(false);
    actions_ = {};
    parent_.changed();
}

void DialogHost::show(std::string text, Actions actions, bool cancel, bool yesNo)
{
    dismiss();
    ++generation_;
    GuiManager& manager = GuiManager::instance();
    savedCharFocus_ = manager.charFocusExists() ? &manager.charFocus() : nullptr;
    manager.removeCharFocus();
    suppressMenuFocus(true);

    const MachGuiMessageBox::MBType type = yesNo ? MachGuiMessageBox::MBYESNO
        : cancel ? MachGuiMessageBox::MBOKCANCEL : MachGuiMessageBox::MBOK;
    dialog_ = std::make_unique<MachGuiMessageBox>(
        parent_, text, type, [this](bool accepted) { respond(accepted); });
    actions_ = std::move(actions);
    parent_.getSharedBitmaps()->createUpdateNamedBitmap(
        "msgbox", cancel ? "gui/menu/msgbox2.bmp" : "gui/menu/msgbox.bmp", Gui::uiScaleFactor());
}

void DialogHost::suppressMenuFocus(bool suppressed)
{
    for (GuiDisplayable* control : GuiManager::instance().focusChain())
        control->suppressFocus(suppressed);
}

} // namespace MachGui
