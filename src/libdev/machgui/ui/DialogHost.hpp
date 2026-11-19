#pragma once

#include "gui/ResourceString.hpp"

#include "base/base.hpp"

#include <functional>
#include <memory>

class GuiDisplayable;
class GuiRoot;
class MachGuiMessageBox;

namespace MachGui
{

class DialogHost
{
public:
    struct Actions
    {
        // Return false to leave the dialog open.
        std::function<bool()> onOk{};
        std::function<bool()> onCancel{};
    };

    explicit DialogHost(GuiRoot& parent);
    ~DialogHost();

    void notice(uint stringId);
    void notice(uint stringId, Actions actions);
    void notice(uint stringId, const GuiStrings& replacements);
    void confirm(uint stringId, Actions actions, bool yesNo = false);
    void confirm(uint stringId, Actions actions, const GuiStrings& replacements);

    bool isOpen() const;
    void update();
    void respond(bool accepted);
    void dismiss();

private:
    void show(std::string text, Actions actions, bool cancel, bool yesNo);
    void suppressMenuFocus(bool suppressed);

    GuiRoot& parent_;
    std::unique_ptr<MachGuiMessageBox> dialog_{};
    GuiDisplayable* savedCharFocus_{};
    Actions actions_{};
    std::size_t generation_{};
};

} // namespace MachGui
