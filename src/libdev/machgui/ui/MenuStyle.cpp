#include "MenuStyle.hpp"

#include "machgui/gui.hpp"
#include "render/BmpFont.hpp"
#include "render/Font.hpp"
#include "render/TextOptions.hpp"

namespace
{

struct MenuStyle
{
    std::string smallFontDark;
    std::string smallFontLight;
    std::string smallFontWhite;
};

MenuStyle& menuStyle()
{
    static MenuStyle style;
    return style;
}

} // namespace

namespace MachGui::Menu
{

const std::string& smallFontDark()
{
    return menuStyle().smallFontDark;
}

const std::string& smallFontLight()
{
    return menuStyle().smallFontLight;
}

const std::string& smallFontWhite()
{
    return menuStyle().smallFontWhite;
}

std::string fontPath(const std::string& name)
{
    // The scale belongs to the file names, not to the font: one manifest describes the
    // font at every size, and says which art to take for the size asked for.
    const int scale = static_cast<int>(Gui::uiScaleFactor());
    const std::string suffix = scale > 1 ? "_" + std::to_string(scale) + "x" : "";

    return "gui/fonts/" + name + suffix + ".json";
}

void updateFonts()
{
    menuStyle().smallFontDark = fontPath("menu_shadow");
    menuStyle().smallFontLight = fontPath("menu_green");
    menuStyle().smallFontWhite = fontPath("menu_gold");
}

const Gui::Colour highlightedTextColor()
{
    static const Gui::Colour c = Gui::Colour::fromString("#101863").value_or(Gui::Colour{});
    return c;
}

const Gui::Colour lightTextColor()
{
    static const Gui::Colour c = Gui::Colour::fromString("#e5dd95").value_or(Gui::Colour{});
    return c;
}

const Gui::Colour focusedTextColor()
{
    static const Gui::Colour c = Gui::Colour::fromString("#f4e900").value_or(Gui::Colour{});
    return c;
}

const Ren::Font& font()
{
    static const int pxSize = MachGui::menuScaleFactor() > 1 ? 35 : 18;
    static const Ren::Font *font = Ren::Font::getFont("U001/u001con-bol", pxSize);
    ASSERT(font, "Unable to load menu font");
    return *font;
}

const Ren::TextOptions& menuLightTextOptions()
{
    static Ren::TextOptions options(lightTextColor());
    options.setLetterSpacing(MachGui::menuScaleFactor() > 1 ? 3 : 1);

    return options;
}

} // namespace MachGui::Menu
