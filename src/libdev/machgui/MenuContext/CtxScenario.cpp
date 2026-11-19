/*
 * C T X S C E N R . C P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

//  Definitions of non-inline non-template methods and global functions

#include "machgui/MenuContext/CtxScenario.hpp"

#include "machgui/ui/MenuAnimations.hpp"
#include "gui/Root.hpp"

#include "machgui/SingleSelectionListBox.hpp"
#include "machgui/SingleSelectionListBoxItem.hpp"
#include "machgui/db/Database.hpp"
#include "machgui/db/DbPlanet.hpp"
#include "machgui/db/DbPlayer.hpp"
#include "machgui/db/DbPlayerScenario.hpp"
#include "machgui/db/DbScenario.hpp"
#include "machgui/db/DbSystem.hpp"
#include "machgui/db/DbTextData.hpp"
#include "machgui/gui.hpp"
#include "machgui/internal/strings.hpp"
#include "machgui/menus_helper.hpp"
#include "machgui/ui/MenuButton.hpp"
#include "machgui/ui/ScrollableText.hpp"
#include "machgui/ui/TitledPanel.hpp"

#include "gui/Image.hpp"
#include "gui/ResolvedUiString.hpp"

#include "ani/AniSmacker.hpp"
#include "ani/AniSmackerRegular.hpp"
#include "base/Diag.hpp"
#include "system/PathName.hpp"

//////////////////////////////////////////////////////////////////////////////////////////////

namespace
{

bool scenarioCompleted(MachGuiDbScenario& scenario)
{
    auto& database = MachGuiDatabase::instance();
    MachGuiDbPlayerScenario* pPlayerScenario = nullptr;
    if (!database.hasCurrentPlayer() || !database.currentPlayer().hasPlayed(scenario, &pPlayerScenario))
        return false;

    ASSERT(pPlayerScenario, "failed to get player scenario information");
    return pPlayerScenario->hasWon();
}

bool planetCompleted(MachGuiDbPlanet& planet)
{
    for (uint index = 0; index != planet.nScenarios(); ++index)
    {
        if (!scenarioCompleted(planet.scenario(index)))
            return false;
    }
    return true;
}

bool systemCompleted(MachGuiDbSystem& system)
{
    for (uint index = 0; index != system.nPlanets(); ++index)
    {
        if (!planetCompleted(system.planet(index)))
            return false;
    }
    return true;
}

std::string markedName(const std::string& name, bool completed)
{
    return completed ? MachGui::wonSymbolText() + name : name;
}

} // namespace

MachGuiCtxScenario::MachGuiCtxScenario(
    GuiRoot* pMenuRoot,
    MachGui::MenuNavigation& navigation,
    MachGui::MenuAnimations& media,
    std::function<void(MachGuiDbScenario&)> selectScenario)
    : MachGui::GameMenuContext("sl", pMenuRoot, navigation)
    , media_(media)
    , selectScenario_(std::move(selectScenario))
{
#ifdef DEMO
    constexpr MachGui::MenuScreen cancelScreen = MachGui::CTX_MAINMENU;
#else
    constexpr MachGui::MenuScreen cancelScreen = MachGui::CTX_CAMPAIGN;
#endif
    // Regular menu buttons...
    MachGuiMenuButton* pOkBtn = new MachGuiMenuButton(
        pMenuRoot,
        Gui::Box(362, 305, 532, 343) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_OK,
        open(MachGui::CTX_BRIEFING));
    MachGuiMenuButton* pCancelBtn = new MachGuiMenuButton(
        pMenuRoot,
        Gui::Box(362, 400, 532, 438) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_CANCEL,
        open(cancelScreen));

    pCancelBtn->escapeControl(true);
    pOkBtn->defaultControl(true);
    setKeyActions(open(MachGui::CTX_BRIEFING), open(cancelScreen));

    using MachGui::Menu::addTitledSelectionList;
    pSystemList_ = addTitledSelectionList(pMenuRoot, Gui::Box(38, 27, 251, 120), IDS_MENULB_SYSTEM);
    pPlanetList_ = addTitledSelectionList(pMenuRoot, Gui::Box(38, 140, 251, 254), IDS_MENULB_PLANET);
    pScenarioList_ = addTitledSelectionList(pMenuRoot, Gui::Box(38, 274, 251, 453), IDS_MENULB_SCENARIO);

    pTextInfo_ = MachGuiScrollableText::createWithScrollBar(
        pMenuRoot, Gui::Box(338, 155, 556, 260), { .gap = 1, .bottomInset = 1 });

#ifdef DEMO
    if (!MachGuiDatabase::instance().nPlayers())
    {
        MachGuiDbPlayer& newPlayer = MachGuiDatabase::instance().addPlayer("Dummy");
        MachGuiDatabase::instance().currentPlayer(&newPlayer);
        MachGuiDatabase::instance().writeDatabase();
    }
    else
    {
        MachGuiDbPlayer& player = MachGuiDatabase::instance().player(0);
        MachGuiDatabase::instance().currentPlayer(&player);
    }
#endif

    workOutWhichScenarioToDefaultTo();
    updateSystemList();

    TEST_INVARIANT;
}

MachGuiCtxScenario::~MachGuiCtxScenario()
{

    TEST_INVARIANT;
}

void MachGuiCtxScenario::CLASS_INVARIANT
{
    INVARIANT(this != nullptr);
}

std::ostream& operator<<(std::ostream& o, const MachGuiCtxScenario& t)
{

    o << "MachGuiCtxScenario " << static_cast<const void*>(&t) << " start" << std::endl;
    o << "MachGuiCtxScenario " << static_cast<const void*>(&t) << " end" << std::endl;

    return o;
}

// virtual
void MachGuiCtxScenario::update()
{
    animations_.update();
}

void MachGuiCtxScenario::updateSystemList()
{
    uint numSystems = MachGuiDatabase::instance().nCampaignSystems();
    bool selectFirstItem = true;
    MachGuiSingleSelectionListBoxItem* pFirstItem = nullptr;
    MachGuiDbSystem* pFirstSystem = nullptr;

    for (uint loop = 0; loop < numSystems; ++loop)
    {
        MachGuiDbSystem& system = MachGuiDatabase::instance().campaignSystem(loop);

        if (system.isAvailable()
#ifndef PRODUCTION
            || getenv("cb_showallscenarios")
#endif
        )
        {
            auto* pItem = new MachGuiSingleSelectionListBoxItem(
                pSystemList_, pSystemList_->width(),
                markedName(system.menuString(), systemCompleted(system)));
            pItem->setSelectedCallback([this, &system] { updatePlanetList(system); });
            pItem->setActivationHandler([this, pItem, &system] {
                pItem->selectThisItem();
                updateDisplayedInfo(system.textData().campaignText(), SysPathName(system.campaignPicture()));
            });
            // Store first item in list
            if (! pFirstItem)
            {
                pFirstItem = pItem;
                pFirstSystem = &system;
            }

            // See if this is the next system to be played
            if (pDefaultScenario_ && &pDefaultScenario_->planet().system() == &system)
            {
                pItem->selectThisItem();
                selectFirstItem = false;
                // Display info about this system, planet or scenario
                if (pDefaultScenario_ == &pDefaultScenario_->planet().scenario(0))
                {
                    if (&pDefaultScenario_->planet() == &pDefaultScenario_->planet().system().planet(0))
                    {
                        // Display system information
                        updateDisplayedInfo(system.textData().campaignText(), SysPathName(system.campaignPicture()));
                    }
                    else
                    {
                        // Display planet information
                        updateDisplayedInfo(
                            pDefaultScenario_->planet().textData().campaignText(),
                            SysPathName(pDefaultScenario_->planet().campaignPicture()));
                    }
                }
                else
                {
                    // Display scenario information
                    updateDisplayedInfo(
                        pDefaultScenario_->textData().campaignText(),
                        SysPathName(pDefaultScenario_->campaignPicture()));
                }
            }
        }
    }

    if (selectFirstItem)
    {
        ASSERT(pFirstItem, "no systems in list box");
        ASSERT(pFirstSystem, "failed to store pointer to system");

        pFirstItem->selectThisItem();
        // Display info about this system
        updateDisplayedInfo(pFirstSystem->textData().campaignText(), SysPathName(pFirstSystem->campaignPicture()));
    }

    pSystemList_->childrenUpdated();
}

void MachGuiCtxScenario::updatePlanetList(MachGuiDbSystem& system)
{
    // Delete all items from list
    pPlanetList_->deleteAllItems();

    // Redraw backdrop to list
    auto* shared = pMenuRoot_->getSharedBitmaps();
    auto backdrop = shared->getNamedBitmap("backdrop");
    shared->blitNamedBitmapFromArea(
        backdrop,
        pPlanetList_->absoluteBoundary(),
        pPlanetList_->absoluteBoundary().minCorner(),
        [shared, backdrop](const Gui::Box& box) {
            using namespace machgui::helper::menus;
            return centered_bitmap_transform(
                box,
                shared->getWidthOfNamedBitmap(backdrop),
                shared->getHeightOfNamedBitmap(backdrop));
        });

    // Insert new items into list
    uint numPlanets = system.nPlanets();
    bool selectFirstItem = true;
    MachGuiSingleSelectionListBoxItem* pFirstItem = nullptr;

    for (uint loop = 0; loop < numPlanets; ++loop)
    {
        MachGuiDbPlanet& planet = system.planet(loop);

        if (planet.isAvailable()
#ifndef PRODUCTION
            || getenv("cb_showallscenarios")
#endif
        )
        {
            auto* pItem = new MachGuiSingleSelectionListBoxItem(
                pPlanetList_, pPlanetList_->width(),
                markedName(planet.menuString(), planetCompleted(planet)));
            pItem->setSelectedCallback([this, &planet] { updateScenarioList(planet); });
            pItem->setActivationHandler([this, pItem, &planet] {
                pItem->selectThisItem();
                updateDisplayedInfo(planet.textData().campaignText(), SysPathName(planet.campaignPicture()));
            });

            // Store first item in list
            if (! pFirstItem)
            {
                pFirstItem = pItem;
            }

            // See if this is the next planet to be played
            if (pDefaultScenario_ && &pDefaultScenario_->planet() == &planet)
            {
                pItem->selectThisItem();
                selectFirstItem = false;
            }
        }
    }

    if (selectFirstItem)
    {
        ASSERT(pFirstItem, "no planets in list box");

        pFirstItem->selectThisItem();
    }

    pPlanetList_->childrenUpdated();
}

void MachGuiCtxScenario::updateScenarioList(MachGuiDbPlanet& planet)
{
    // Delete all items from list
    pScenarioList_->deleteAllItems();

    // Redraw backdrop to list
    auto* shared = pMenuRoot_->getSharedBitmaps();
    auto backdrop = shared->getNamedBitmap("backdrop");
    shared->blitNamedBitmapFromArea(
        backdrop,
        pScenarioList_->absoluteBoundary(),
        pScenarioList_->absoluteBoundary().minCorner(),
        [shared, backdrop](const Gui::Box& box) {
            using namespace machgui::helper::menus;
            return centered_bitmap_transform(
                box,
                shared->getWidthOfNamedBitmap(backdrop),
                shared->getHeightOfNamedBitmap(backdrop));
        });

    // Insert new items into list
    uint numScenarios = planet.nScenarios();
    bool selectFirstItem = true;
    MachGuiSingleSelectionListBoxItem* pFirstItem = nullptr;

    for (uint loop = 0; loop < numScenarios; ++loop)
    {
        MachGuiDbScenario& scenario = planet.scenario(loop);

        if (scenario.isAvailable()
#ifndef PRODUCTION
            || getenv("cb_showallscenarios")
#endif
        )
        {
            auto* pItem = new MachGuiSingleSelectionListBoxItem(
                pScenarioList_, pScenarioList_->width(),
                markedName(scenario.menuString(), scenarioCompleted(scenario)));
            pItem->setSelectedCallback([this, &scenario] { updateSelectedScenario(scenario); });
            pItem->setActivationHandler([this, pItem, &scenario] {
                pItem->selectThisItem();
                updateDisplayedInfo(scenario.textData().campaignText(), SysPathName(scenario.campaignPicture()));
            });

            // Store first item in list
            if (! pFirstItem)
            {
                pFirstItem = pItem;
            }

            // See if this is the next scenario to be played
            if (pDefaultScenario_ == &scenario)
            {
                pItem->selectThisItem();
                selectFirstItem = false;
            }
        }
    }

    if (selectFirstItem)
    {
        ASSERT(pFirstItem, "no scenarios in list box");

        pFirstItem->selectThisItem();
    }

    pScenarioList_->childrenUpdated();
}

void MachGuiCtxScenario::updateSelectedScenario(MachGuiDbScenario& scenario)
{
    PRE(MachGuiDatabase::instance().hasCurrentPlayer());

    selectScenario_(scenario);

    MachGuiDatabase::instance().currentPlayer().lastSelectedScenario(&scenario);
}

void MachGuiCtxScenario::updateDisplayedInfo(const std::string& text, SysPathName animation)
{
    if (pImage_)
    {
        delete pImage_;
        pImage_ = nullptr;
    }
    media_.clear();
    WAYNE_STREAM("MachGuiCtxScenario::updateSelectedScenario animation filename: " << animation << std::endl);

    if (! animation.existsAsFile())
    {
        animation = SysPathName("gui/menu/cds.smk");
    }

    if (animation.existsAsFile())
    {
        const Gui::Coord animationCoord = Gui::Coord(342, 32) * MachGui::menuScaleFactor();
        if (animation.extension() == "smk")
        {
            // File is smacker file
            const auto& topLeft = getBackdropTopLeft();
            AniSmacker* pSmackerAnimation = new AniSmackerRegular(
                animation,
                animationCoord.x() + topLeft.second,
                animationCoord.y() + topLeft.first);
            pSmackerAnimation->setScaleFactor(MachGui::menuScaleFactor());
            media_.add(pSmackerAnimation);
        }
        else if (animation.extension() == "bmp")
        {
            // File is a bitmap
            pImage_ = new GuiImage(
                pMenuRoot_,
                animationCoord,
                MachGui::getScaledImage(animation.pathname(), MachGui::menuScaleFactor()));
        }
    }
    media_.play();
    pTextInfo_->setText(text);
}

void MachGuiCtxScenario::workOutWhichScenarioToDefaultTo()
{
    PRE(MachGuiDatabase::instance().hasCurrentPlayer());

    pDefaultScenario_ = MachGuiDatabase::instance().currentPlayer().lastSelectedScenario();
}

// virtual
void MachGuiCtxScenario::leavingMenu()
{
    MachGuiDatabase::instance().writeDatabase();
}

/* End CTXSCENR.CPP *************************************************/
