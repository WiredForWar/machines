/*
 * M E N U T E X T . H P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

#pragma once

#include "gui/Displayable.hpp"

#include "system/PathName.hpp"
#include "gui/ResolvedUiString.hpp"
#include "render/TextOptions.hpp"

using strings = std::vector<std::string>;

class MachGuiMenuText : public GuiDisplayable
// Canonical form revoked
{
public:
    MachGuiMenuText(
        GuiDisplayable* pParent,
        const Gui::Box& box,
        const ResolvedUiString& str,
        const SysPathName& bitmapFontPath,
        Gui::Alignment alignment = Gui::AlignCenter);

    MachGuiMenuText(
        GuiDisplayable* pParent,
        const Gui::Box& box,
        const ResolvedUiString& str,
        const Ren::Font& font,
        const Ren::TextOptions& options,
        Gui::Alignment alignment = Gui::AlignCenter);
    ~MachGuiMenuText() override;

    void CLASS_INVARIANT;

    // The size the text needs as it is already broken into lines.
    Gui::Size sizeHint() const override;
    int baselineAt(MATHEX_SCALAR height) const override;

    static strings chopUpText(const std::string& text, size_t maxWidth, const GuiBmpFont& font);
    static strings chopUpText(
        const std::string& text, size_t maxWidth, const Ren::Font& font, const Ren::TextOptions& options);

protected:
    void doDisplay() override;

private:
    friend std::ostream& operator<<(std::ostream& o, const MachGuiMenuText& t);

    MachGuiMenuText(const MachGuiMenuText&) = delete;
    MachGuiMenuText& operator=(const MachGuiMenuText&) = delete;

    std::size_t lineWidth(const std::string& line) const;
    std::size_t textHeight() const;

    SysPathName bitmapFontPath_;
    int fontHeight_{};
    const Ren::Font* font_{};
    const Ren::TextOptions textOptions_;
    strings strings_;
    Gui::Alignment alignment_{};
};
