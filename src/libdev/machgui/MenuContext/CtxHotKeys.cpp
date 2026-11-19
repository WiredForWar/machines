/*
 * C T X H O T K Y . C P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

//  Definitions of non-inline non-template methods and global functions

#include "machgui/MenuContext/CtxHotKeys.hpp"

#include "machgui/ui/MenuAnimations.hpp"
#include "gui/Root.hpp"

#include "machgui/InputRegistry.hpp"
#include "machgui/gui.hpp"
#include "machgui/internal/strings.hpp"
#include "machgui/ui/MenuButton.hpp"
#include "machgui/ui/MenuStyle.hpp"
#include "machgui/ui/MenuText.hpp"

#include "gui/Container.hpp"
#include "gui/Font.hpp"
#include "gui/Layout.hpp"

#include "ani/AniSmacker.hpp"
#include "ani/AniSmackerRegular.hpp"
#include "render/Font.hpp"
#include "system/PathName.hpp"

#include <algorithm>
#include <array>
#include <fstream>
#include <memory>

MachGuiCtxHotKeys::MachGuiCtxHotKeys(
    GuiRoot* pMenuRoot,
    MachGui::MenuNavigation& navigation,
    MachGui::MenuAnimations& media)
    : MachGui::GameMenuContext("so", pMenuRoot, navigation)
    , media_(media)
{
    const int scale = MachGui::menuScaleFactor();
    const int panelHeight = (338 - 15) * scale;
    const int actionWidth = 111 * scale;
    const int keyWidth = 131 * scale;
    const int panelWidth = actionWidth + keyWidth;
    const int headingHeight = MachGui::Menu::font().height() + 2 * scale;
    const GuiBmpFont actionFont = Gui::getFont(MachGui::Menu::smallFontLight());
    const int lineHeight = actionFont.height() + scale;
    const int maxLinesInColumn = (panelHeight - headingHeight) / lineHeight;

    struct Column
    {
        GuiContainer* pPanel{};
        std::unique_ptr<GuiGridLayout> pGrid{};
        int usedHeight{};
    };

    std::array<Column, 2> columns;
    for (std::size_t i = 0; i < columns.size(); ++i)
    {
        Column& column = columns[i];
        column.pPanel = new GuiContainer(
            pMenuRoot,
            Gui::Box(Gui::Coord(128 * scale + static_cast<int>(i) * (panelWidth + 2 * scale), 15 * scale), Gui::Size(panelWidth, panelHeight)));
        column.pGrid = std::make_unique<GuiGridLayout>();
        column.pGrid->setColumnMinimumWidth(0, actionWidth);
        column.pGrid->setColumnMinimumWidth(1, keyWidth);
    }

    auto addGap = [](Column& column, int height)
    {
        column.pGrid->setRowMinimumHeight(column.pGrid->rowCount(), height);
        column.usedHeight += height;
    };

    auto addHeading = [&](Column& column, const std::string& heading)
    {
        MachGuiMenuText* pHeading = new MachGuiMenuText(
            column.pPanel,
            Gui::Box(Gui::Coord{}, Gui::Size(panelWidth, headingHeight)),
            heading,
            MachGui::Menu::font(),
            MachGui::Menu::menuLightTextOptions(),
            Gui::AlignLeft | Gui::AlignTop);
        const int height = std::max(headingHeight, static_cast<int>(pHeading->sizeHint().height()));
        const std::size_t row = column.pGrid->rowCount();
        column.pGrid->setRowMinimumHeight(row, height);
        column.pGrid->add(pHeading, row, 0, 1, 2, Gui::AlignTop);
        column.usedHeight += height;
    };

    struct BindingRow
    {
        std::string action;
        std::string keys;
    };

    auto addBinding = [&](Column& column, const BindingRow& binding)
    {
        std::unique_ptr<MachGuiMenuText> pAction = std::make_unique<MachGuiMenuText>(
            column.pPanel,
            Gui::Box(Gui::Coord{}, Gui::Size(actionWidth, lineHeight)),
            binding.action,
            MachGui::Menu::smallFontLight(),
            Gui::AlignLeft | Gui::AlignTop);
        std::unique_ptr<MachGuiMenuText> pKeys = std::make_unique<MachGuiMenuText>(
            column.pPanel,
            Gui::Box(Gui::Coord{}, Gui::Size(keyWidth, lineHeight)),
            binding.keys,
            MachGui::Menu::smallFontWhite(),
            Gui::AlignLeft | Gui::AlignTop);

        const int height = std::max({
            lineHeight,
            static_cast<int>(pAction->sizeHint().height()) + scale,
            static_cast<int>(pKeys->sizeHint().height()) + scale,
        });
        if (column.usedHeight + height > panelHeight)
            return false;

        const std::size_t row = column.pGrid->rowCount();
        column.pGrid->setRowMinimumHeight(row, height);
        column.pGrid->add(pAction.release(), row, 0, Gui::AlignTop);
        column.pGrid->add(pKeys.release(), row, 1, Gui::AlignTop);
        column.usedHeight += height;
        return true;
    };

    constexpr MachGui::KeysDisplayFormat displayFormat = MachGui::KeysDisplayFormat::Compact;
    const MachGui::InputRegistry* inputRegistry = MachGui::inputRegistryImpl();
    const std::vector<std::string> categoryNames = inputRegistry->getCategories();
    std::size_t columnIndex{};
    bool full{};
    for (const std::string& categoryName : categoryNames)
    {
        const MachGui::InputCategoryDetails& category = inputRegistry->getCategoryDetails(categoryName);
        std::vector<BindingRow> bindings;
        bindings.reserve(category.bindIds_.size());
        for (const MachGui::BindId& bindId : category.bindIds_)
        {
            const MachGui::BindDisplayData& data = inputRegistry->getBindDisplayData(bindId, displayFormat);
            if (data.displayName_.empty())
                continue;

            std::string_view action = data.displayName_.asStringView();
            if (actionFont.horizontalAdvance(action) > actionWidth && !data.compactDisplayName_.empty())
                action = data.compactDisplayName_.asStringView();

            bindings.push_back({std::string(action), data.displayBind_});
        }

        if (bindings.empty())
            continue;

        const int remaining = panelHeight - columns[columnIndex].usedHeight;
        if (remaining < headingHeight)
        {
            if (columnIndex + 1 == columns.size())
                break;
            ++columnIndex;
        }
        else if (columnIndex == 0 && categoryName == categoryNames.back()
                 && bindings.size() > static_cast<std::size_t>((remaining - headingHeight) / lineHeight)
                 && bindings.size() <= static_cast<std::size_t>(maxLinesInColumn))
        {
            ++columnIndex;
        }

        addHeading(columns[columnIndex], category.displayName_);
        for (const BindingRow& binding : bindings)
        {
            if (addBinding(columns[columnIndex], binding))
                continue;

            if (columnIndex + 1 == columns.size())
            {
                full = true;
                break;
            }

            // Reserve the heading space for a category continued in the second panel.
            ++columnIndex;
            addGap(columns[columnIndex], headingHeight);
            if (!addBinding(columns[columnIndex], binding))
            {
                full = true;
                break;
            }
        }

        if (full)
            break;
        addGap(columns[columnIndex], lineHeight);
    }

    for (Column& column : columns)
        column.pPanel->setLayout(std::move(column.pGrid));

    if (scale == 1)
    {
        // Add flick to bottom left of window
        SysPathName hotkeySmackerFile("flics/gui/hotkeys.smk");

        // Play animation only if it exists
        if (hotkeySmackerFile.existsAsFile())
        {
            const auto& topLeft = getBackdropTopLeft();
            AniSmacker* pSmackerAnimation = new AniSmackerRegular(
                hotkeySmackerFile,
                MachGui::menuScaleFactor() * 430 + topLeft.second,
                MachGui::menuScaleFactor() * 199 + topLeft.first);
            pSmackerAnimation->setScaleFactor(MachGui::menuScaleFactor());
            media_.add(pSmackerAnimation);
        }
    }

    MachGuiMenuButton* pContinueBtn = new MachGuiMenuButton(
        pMenuRoot,
        Gui::Box(351, 420, 553, 464) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_CONTINUE,
        open(MachGui::CTX_INGAMEOP));
    setKeyActions(open(MachGui::CTX_INGAMEOP), open(MachGui::CTX_INGAMEOP));
    new MachGuiMenuText(
        pMenuRoot,
        Gui::Box(42, 353, 224, 464) * MachGui::menuScaleFactor(),
        IDS_MENU_HOTKEYS,
        MachGui::Menu::font(),
        MachGui::Menu::menuLightTextOptions());

    pContinueBtn->escapeControl(true);

    TEST_INVARIANT;
}

MachGuiCtxHotKeys::~MachGuiCtxHotKeys()
{
    TEST_INVARIANT;
}

void MachGuiCtxHotKeys::CLASS_INVARIANT
{
    INVARIANT(this != nullptr);
}

std::ostream& operator<<(std::ostream& o, const MachGuiCtxHotKeys& t)
{

    o << "MachGuiCtxHotKeys " << static_cast<const void*>(&t) << " start" << std::endl;
    o << "MachGuiCtxHotKeys " << static_cast<const void*>(&t) << " end" << std::endl;

    return o;
}

// virtual
void MachGuiCtxHotKeys::update()
{
    animations_.update();
}

void MachGuiCtxHotKeys::readHotkeyData(const std::string& hotKeyDataFileName, std::string& hotkeyString, uint& linesInString)
{
    SysPathName hotKeyFilePath = SysPathName(hotKeyDataFileName);
    std::string path = std::string(hotKeyDataFileName.c_str());

    if (hotKeyFilePath.containsCapitals() && !hotKeyFilePath.existsAsFile())
    {
        std::transform(path.begin(), path.end(), path.begin(), [](unsigned char c) { return std::tolower(c); });
    }

    ASSERT(hotKeyFilePath.insensitiveExistsAsFile(), hotKeyFilePath.c_str());
    std::ifstream hotKeyFile(path.c_str());
    char nextChar;
    uint noLines = 0;

    while (hotKeyFile.get(nextChar))
    {
        if (nextChar == '\n')
            ++noLines;
        hotkeyString += nextChar;
    }
    linesInString = noLines;
}
/* End CTXHOTKY.CPP *************************************************/
