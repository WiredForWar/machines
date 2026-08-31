#include "machgui/Icons.hpp"

#include "render/Utf8.hpp"

namespace MachGui::Icon
{

std::string text(char32_t icon)
{
    return Ren::Unicode::toUtf8(icon);
}

} // namespace MachGui::Icon
