/*
 * C T X S C E N R . C P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

//  Definitions of non-inline non-template methods and global functions

#include "machgui/MenuContext/CtxScenario.hpp"

#include "machgui/SingleSelectionListBox.hpp"
#include "machgui/SingleSelectionListBoxItem.hpp"
#include "machgui/StartupData.hpp"
#include "machgui/StartupScreens.hpp"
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
#include "machgui/ui/VerticalScrollBar.hpp"

#include "gui/Container.hpp"
#include "gui/Event.hpp"
#include "gui/Image.hpp"
#include "gui/ResolvedUiString.hpp"

#include "ani/AniSmacker.hpp"
#include "ani/AniSmackerRegular.hpp"
#include "base/Diag.hpp"
#include "system/PathName.hpp"

//////////////////////////////////////////////////////////////////////////////////////////////

class MachGuiSystemPlanetScenarioListBox : public MachGuiSingleSelectionListBox
{
public:
    MachGuiSystemPlanetScenarioListBox(
        GuiDisplayable* pParent,
        const Gui::Box& box,
        size_t horizontalSpacing,
        size_t verticalSpacing,
        size_t scrollInc)
        : MachGuiSingleSelectionListBox(pParent, box, horizontalSpacing, verticalSpacing, scrollInc)
    {
    }

    void doNavSelectNewItem(MachGuiSingleSelectionListBoxItem* pItem) override;
};

//////////////////////////////////////////////////////////////////////////////////////////////

class MachGuiSystemPlanetScenarioListBoxItem : public MachGuiSingleSelectionListBoxItem
{
public:
    MachGuiSystemPlanetScenarioListBoxItem(
        MachGuiStartupScreens* pStartupScreens,
        MachGuiSingleSelectionListBox* pListBox,
        size_t width,
        const std::string& text)
        : MachGuiSingleSelectionListBoxItem(pStartupScreens, pListBox, width, text)
    {
    }

    virtual void updateDisplayInfo() = 0;

    void doHandleMouseClickEvent(const GuiMouseEvent& rel) override
    {
        MachGuiSingleSelectionListBoxItem::doHandleMouseClickEvent(rel);

        if (rel.leftButton() == Gui::PRESSED)
        {
            updateDisplayInfo();
        }
    }
};

//////////////////////////////////////////////////////////////////////////////////////////////

// virtual
void MachGuiSystemPlanetScenarioListBox::doNavSelectNewItem(MachGuiSingleSelectionListBoxItem* pItem)
{
    pItem->selectThisItem();

    // Make sure smacker animation and text is updated
    MachGuiSystemPlanetScenarioListBoxItem* pRCItem = reinterpret_cast<MachGuiSystemPlanetScenarioListBoxItem*>(pItem);
    pRCItem->updateDisplayInfo();
}

//////////////////////////////////////////////////////////////////////////////////////////////

class MachGuiPlanetListBoxItem : public MachGuiSystemPlanetScenarioListBoxItem
// Canonical form revoked
{
public:
    MachGuiPlanetListBoxItem(
        MachGuiStartupScreens* pStartupScreens,
        MachGuiSingleSelectionListBox* pListBox,
        size_t width,
        MachGuiDbPlanet& planet,
        MachGuiCtxScenario* pScenarioCtx)
        : MachGuiSystemPlanetScenarioListBoxItem(pStartupScreens, pListBox, width, displayString(planet))
        , planet_(planet)
        , pScenarioCtx_(pScenarioCtx)
    {
    }

    ~MachGuiPlanetListBoxItem() override { }

    static bool allScenariosCompleted(MachGuiDbPlanet& planet)
    {
        // Work out if all the scenarios on this planet have been played and won
        // Iterate through scenarios
        uint numScenarios = planet.nScenarios();

        bool allComplete = true;

        for (uint loop = 0; loop < numScenarios && allComplete; ++loop)
        {
            MachGuiDbScenario& scenario = planet.scenario(loop);

            MachGuiDbPlayerScenario* pPlayerScenario = nullptr;

            if (MachGuiDatabase::instance().hasCurrentPlayer()
                && MachGuiDatabase::instance().currentPlayer().hasPlayed(scenario, &pPlayerScenario)
                && pPlayerScenario->hasWon())
            {
                // Level completed
            }
            else
            {
                allComplete = false;
            }
        }

        return allComplete;
    }

protected:
    void select() override
    {
        MachGuiSingleSelectionListBoxItem::select();

        pScenarioCtx_->updateScenarioList(planet_);
    }

    void updateDisplayInfo() override
    {
        pScenarioCtx_->updateDisplayedInfo(planet_.textData().campaignText(), SysPathName(planet_.campaignPicture()));
    }

    static std::string displayString(MachGuiDbPlanet& planet)
    {
        std::string retValue;

        if (allScenariosCompleted(planet))
        {
            retValue = MachGui::wonSymbolText();
        }

        retValue += planet.menuString();

        return retValue;
    }

private:
    MachGuiPlanetListBoxItem(const MachGuiPlanetListBoxItem&);
    MachGuiPlanetListBoxItem& operator=(const MachGuiPlanetListBoxItem&);

    // Data members...
    MachGuiDbPlanet& planet_;
    MachGuiCtxScenario* pScenarioCtx_;
};

//////////////////////////////////////////////////////////////////////////////////////////////

class MachGuiSystemListBoxItem : public MachGuiSystemPlanetScenarioListBoxItem
// Canonical form revoked
{
public:
    MachGuiSystemListBoxItem(
        MachGuiStartupScreens* pStartupScreens,
        MachGuiSingleSelectionListBox* pListBox,
        size_t width,
        MachGuiDbSystem& system,
        MachGuiCtxScenario* pScenarioCtx)
        : MachGuiSystemPlanetScenarioListBoxItem(pStartupScreens, pListBox, width, displayString(system))
        , system_(system)
        , pScenarioCtx_(pScenarioCtx)
    {
    }

    ~MachGuiSystemListBoxItem() override { }

protected:
    void select() override
    {
        MachGuiSingleSelectionListBoxItem::select();

        pScenarioCtx_->updatePlanetList(system_);
    }

    void updateDisplayInfo() override
    {
        pScenarioCtx_->updateDisplayedInfo(system_.textData().campaignText(), SysPathName(system_.campaignPicture()));
    }

    static std::string displayString(MachGuiDbSystem& system)
    {
        std::string retValue;

        if (allPlanetsCompleted(system))
        {
            retValue = MachGui::wonSymbolText();
        }

        retValue += system.menuString();

        return retValue;
    }

private:
    MachGuiSystemListBoxItem(const MachGuiSystemListBoxItem&);
    MachGuiSystemListBoxItem& operator=(const MachGuiSystemListBoxItem&);

    // Work out if all the planets in this system have been played and won
    static bool allPlanetsCompleted(MachGuiDbSystem& system)
    {
        uint numPlanets = system.nPlanets();

        bool allComplete = true;

        for (uint loop = 0; loop < numPlanets && allComplete; ++loop)
        {
            MachGuiDbPlanet& planet = system.planet(loop);

            allComplete = MachGuiPlanetListBoxItem::allScenariosCompleted(planet);
        }

        return allComplete;
    }

    // Data members...
    MachGuiDbSystem& system_;
    MachGuiCtxScenario* pScenarioCtx_;
};

//////////////////////////////////////////////////////////////////////////////////////////////

class MachGuiScenarioListBoxItem : public MachGuiSystemPlanetScenarioListBoxItem
// Canonical form revoked
{
public:
    MachGuiScenarioListBoxItem(
        MachGuiStartupScreens* pStartupScreens,
        MachGuiSingleSelectionListBox* pListBox,
        size_t width,
        MachGuiDbScenario& scenario,
        MachGuiCtxScenario* pScenarioCtx)
        : MachGuiSystemPlanetScenarioListBoxItem(pStartupScreens, pListBox, width, displayString(scenario))
        , scenario_(scenario)
        , pScenarioCtx_(pScenarioCtx)
    {
    }

    ~MachGuiScenarioListBoxItem() override { }

protected:
    static std::string displayString(MachGuiDbScenario& scenario)
    {
        std::string retValue;
        MachGuiDbPlayerScenario* pPlayerScenario = nullptr;

        if (MachGuiDatabase::instance().hasCurrentPlayer()
            && MachGuiDatabase::instance().currentPlayer().hasPlayed(scenario, &pPlayerScenario))
        {
            ASSERT(pPlayerScenario, "failed to get player scenario information");

            if (pPlayerScenario->hasWon())
            {
                retValue = MachGui::wonSymbolText();
            }
        }

        retValue += scenario.menuString();

        return retValue;
    }

    void select() override
    {
        MachGuiSingleSelectionListBoxItem::select();

        pScenarioCtx_->updateSelectedScenario(scenario_);
    }

    void updateDisplayInfo() override
    {
        pScenarioCtx_->updateDisplayedInfo(
            scenario_.textData().campaignText(),
            SysPathName(scenario_.campaignPicture()));
    }

private:
    MachGuiScenarioListBoxItem(const MachGuiScenarioListBoxItem&);
    MachGuiScenarioListBoxItem& operator=(const MachGuiScenarioListBoxItem&);

    // Data members...
    MachGuiDbScenario& scenario_;
    MachGuiCtxScenario* pScenarioCtx_;
};

//////////////////////////////////////////////////////////////////////////////////////////////

MachGuiCtxScenario::MachGuiCtxScenario(MachGuiStartupScreens* pStartupScreens)
    : MachGui::GameMenuContext("sl", pStartupScreens)
{
    // Regular menu buttons...
    MachGuiMenuButton* pOkBtn = new MachGuiMenuButton(
        pStartupScreens,
        pStartupScreens,
        Gui::Box(362, 305, 532, 343) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_OK,
        MachGui::ButtonEvent::OK);
    MachGuiMenuButton* pCancelBtn = new MachGuiMenuButton(
        pStartupScreens,
        pStartupScreens,
        Gui::Box(362, 400, 532, 438) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_CANCEL,
        MachGui::ButtonEvent::EXIT);

    pCancelBtn->escapeControl(true);
    pOkBtn->defaultControl(true);

    const auto addListSection = [&](const Gui::Box& box, const ResolvedUiString& heading) {
        auto* pContent = MachGui::Menu::addTitledPanel(pStartupScreens, box, heading);
        return new MachGuiSystemPlanetScenarioListBox(
            pContent,
            Gui::Box(Gui::Coord{}, pContent->size()),
            1000,
            MachGuiSingleSelectionListBoxItem::reqHeight(),
            1);
    };

    pSystemList_ = addListSection(Gui::Box(38, 27, 251, 120), IDS_MENULB_SYSTEM);
    pPlanetList_ = addListSection(Gui::Box(38, 140, 251, 254), IDS_MENULB_PLANET);
    pScenarioList_ = addListSection(Gui::Box(38, 274, 251, 453), IDS_MENULB_SCENARIO);

    pTextInfo_ = new MachGuiScrollableText(pStartupScreens, Gui::Box(338, 155, 556, 260) * MachGui::menuScaleFactor());
    MachGuiVerticalScrollBar::createWholeBar(
        pStartupScreens,
        Gui::Coord(557, 155) * MachGui::menuScaleFactor(),
        104 * MachGui::menuScaleFactor(),
        pTextInfo_);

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
    MachGuiSystemListBoxItem* pFirstItem = nullptr;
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
            MachGuiSystemListBoxItem* pItem
                = new MachGuiSystemListBoxItem(pStartupScreens_, pSystemList_, pSystemList_->width(), system, this);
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
    auto* shared = pStartupScreens_->getSharedBitmaps();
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
    MachGuiPlanetListBoxItem* pFirstItem = nullptr;

    for (uint loop = 0; loop < numPlanets; ++loop)
    {
        MachGuiDbPlanet& planet = system.planet(loop);

        if (planet.isAvailable()
#ifndef PRODUCTION
            || getenv("cb_showallscenarios")
#endif
        )
        {
            MachGuiPlanetListBoxItem* pItem
                = new MachGuiPlanetListBoxItem(pStartupScreens_, pPlanetList_, pPlanetList_->width(), planet, this);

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
    auto* shared = pStartupScreens_->getSharedBitmaps();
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
    MachGuiScenarioListBoxItem* pFirstItem = nullptr;

    for (uint loop = 0; loop < numScenarios; ++loop)
    {
        MachGuiDbScenario& scenario = planet.scenario(loop);

        if (scenario.isAvailable()
#ifndef PRODUCTION
            || getenv("cb_showallscenarios")
#endif
        )
        {
            MachGuiScenarioListBoxItem* pItem
                = new MachGuiScenarioListBoxItem(pStartupScreens_, pScenarioList_, pScenarioList_->width(), scenario, this);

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

    pStartupScreens_->startupData()->scenario(&scenario);

    MachGuiDatabase::instance().currentPlayer().lastSelectedScenario(&scenario);
}

void MachGuiCtxScenario::updateDisplayedInfo(const std::string& text, SysPathName animation)
{
    if (pImage_)
    {
        delete pImage_;
        pImage_ = nullptr;
    }
    pStartupScreens_->clearAllSmackerAnimations();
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
            pStartupScreens_->addSmackerAnimation(pSmackerAnimation);
        }
        else if (animation.extension() == "bmp")
        {
            // File is a bitmap
            pImage_ = new GuiImage(
                pStartupScreens_,
                animationCoord,
                MachGui::getScaledImage(animation.pathname(), MachGui::menuScaleFactor()));
        }
    }
    pStartupScreens_->playSmackerAnimations();
    pTextInfo_->setText(text);
}

void MachGuiCtxScenario::workOutWhichScenarioToDefaultTo()
{
    PRE(MachGuiDatabase::instance().hasCurrentPlayer());

    pDefaultScenario_ = MachGuiDatabase::instance().currentPlayer().lastSelectedScenario();
}

// virtual
bool MachGuiCtxScenario::okayToSwitchContext()
{
    MachGuiDatabase::instance().writeDatabase();

    return true;
}

/* End CTXSCENR.CPP *************************************************/
