#include "gui/gui.hpp"

#include <string>

namespace MachGui::Menu
{

// Where the manifest of a named font is, at the interface's current size. A font is a
// name now rather than a picture: what art it draws from is the manifest's business.
std::string fontPath(const std::string& name);

const std::string& smallFontDark();
const std::string& smallFontLight();
const std::string& smallFontWhite();

const Gui::Colour highlightedTextColor();
const Gui::Colour lightTextColor();
const Gui::Colour focusedTextColor();

const Ren::Font& font();
const Ren::TextOptions& menuLightTextOptions();

void updateFonts();

} // namespace MachGui::Menu
