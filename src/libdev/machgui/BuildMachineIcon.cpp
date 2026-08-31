/*
 * B U I L D M C I . C P P
 * (c) Charybdis Limited, 1997. All Rights Reserved
 */

//  Definitions of non-inline non-template methods and global functions

#include "machgui/BuildMachineIcon.hpp"
#include "machgui/Icons.hpp"
#include "machgui/ProductionBank.hpp"
#include "machgui/ActorBitmaps.hpp"
#include "machgui/ActorStringIdRestorer.hpp"
#include "machgui/InGameScreen.hpp"
#include "machgui/gui.hpp"
#include "machlog/Actors/Actor.hpp"
#include "machlog/Actors/Factory.hpp"
#include "machlog/Tech/ResearchItem.hpp"
#include "machlog/Races.hpp"
#include "gui/Font.hpp"
#include "gui/ResourceString.hpp"
#include "machgui/internal/strings.hpp"
#include "machgui/internal/SoundManager.hpp"

#include <format>

MachBuildMachineIcon::MachBuildMachineIcon(
    GuiDisplayable* pParent,
    MachInGameScreen* pInGameScreen,
    MachProductionBank* pProductionBank,
    MachLogFactory* pFactory,
    const MachLogResearchItem& item)
    : GuiIcon(
        pParent,
        Gui::Coord(0, 0), // Will be relocated by icon sequence parent
        MachGui::getScaledImage(MachActorBitmaps::name(
            item.objectType(),
            item.subType(),
            item.hwLevel(),
            item.weaponCombo(),
            MachLogRaces::instance().playerRace())))
    , pInGameScreen_(pInGameScreen)
    , pProductionBank_(pProductionBank)
    , pFactory_(pFactory)
    , researchItem_(item)
{
    TEST_INVARIANT;
}

MachBuildMachineIcon::~MachBuildMachineIcon()
{
    TEST_INVARIANT;
}

void MachBuildMachineIcon::CLASS_INVARIANT
{
    INVARIANT(this != nullptr);
}

std::ostream& operator<<(std::ostream& o, const MachBuildMachineIcon& t)
{

    o << "MachBuildMachineIcon " << static_cast<const void*>(&t) << " start" << std::endl;
    o << "MachBuildMachineIcon " << static_cast<const void*>(&t) << " end" << std::endl;

    return o;
}

// virtual
void MachBuildMachineIcon::doBeDepressed(const GuiMouseEvent&)
{
    MachGuiSoundManager::instance().playSound("gui/sounds/igclick.wav");
}

// virtual
void MachBuildMachineIcon::doBeReleased(const GuiMouseEvent&)
{
    if (!MachGui::canCommand(pFactory_->race()))
        return;

    // Add the item to the queue
    // TBD: Hardcode sware level of 1 should be obtained from research data once implemented
    pFactory_->buildMachine(
        researchItem_.objectType(),
        researchItem_.subType(),
        researchItem_.hwLevel(),
        researchItem_.swLevel(pFactory_->race()),
        0,
        researchItem_.weaponCombo());

    // Update the icons
    pProductionBank_->updateQueueIcons();
}

// static
size_t MachBuildMachineIcon::reqWidth()
{
    return 42 * Gui::uiScaleFactor(); // TODO : remove hardcoded value
}

// static
size_t MachBuildMachineIcon::reqHeight()
{
    return 42 * Gui::uiScaleFactor(); // TODO : remove hardcoded value
}

// virtual
void MachBuildMachineIcon::doHandleMouseEnterEvent(const GuiMouseEvent& mouseEvent)
{
    GuiIcon::doHandleMouseEnterEvent(mouseEvent);

    GuiString prompt = MachLogActorStringIdRestorer::getActorPromptText(
        researchItem_.objectType(),
        researchItem_.subType(),
        researchItem_.weaponCombo(),
        researchItem_.hwLevel(),
        IDS_BUILD_PROMPT,
        IDS_BUILD_WITH_WEAPON_PROMPT);

    // Add bmu cost to end of prompt text
    const GuiString cost
        = std::format("{}{}", MachGui::Icon::text(MachGui::Icon::Bmu), researchItem_.factoryInstanceCost());

    prompt += "\n" + Gui::formatResourceString(IDS_COST, cost);

    // Set the cursor prompt
    pInGameScreen_->setCursorPromptText(prompt);
}

// virtual
void MachBuildMachineIcon::doHandleMouseExitEvent(const GuiMouseEvent& mouseEvent)
{
    // Clear the cursor prompt string
    pInGameScreen_->clearCursorPromptText();

    GuiIcon::doHandleMouseExitEvent(mouseEvent);
}

/* End BUILDMCI.CPP *************************************************/
