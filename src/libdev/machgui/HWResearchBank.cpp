/*
 * (c) Charybdis Limited, 1997. All Rights Reserved
 */

//  Definitions of non-inline non-template methods and global functions

#include "machgui/BufferScrollButton.hpp"
#include "machgui/HWResearchBank.hpp"
#include "machgui/HWResearchBankIcons.hpp"
#include "machgui/gui.hpp"
#include "machgui/InGameScreen.hpp"
#include "machgui/ControlPanel.hpp"
#include "machlog/World/MachLog.hpp"
#include "machlog/Actors/HardwareLab.hpp"
#include "machlog/Tech/ResearchItem.hpp"
#include "gui/gui.hpp"
#include "gui/Layout.hpp"
#include "gui/ProgressBar.hpp"
#include "gui/Icon.hpp"
#include "device/ButtonEvent.hpp"
#include "machgui/internal/SoundManager.hpp"

#include <algorithm>

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//////
// ******************************************* Code for MachHWResearchBank *************************************
//////

/* ////////////////////////////////////////////// constructor /////////////////////////////////////////////////// */

MachHWResearchBank::MachHWResearchBank(
    GuiDisplayable* pParent,
    const Gui::Boundary& relativeBoundary,
    MachLogHardwareLab* pHardwareLab,
    MachInGameScreen* pInGameScreen)
    : GuiContainer(pParent, relativeBoundary, GuiDisplayable::LAYER3)
    , pHardwareLab_(pHardwareLab)
    , pIcons_(nullptr)
    , observingLab_(false)
{
    // Construct the icon sequence depicting the queue
    pIcons_ = new MachHWResearchBankIcons(
        this,
        Gui::Box(Gui::Coord(), MachHWResearchBankIcons::reqWidth(), MachHWResearchBankIcons::reqHeight()),
        pHardwareLab_,
        pInGameScreen);

    // Become an observer of the lab
    pHardwareLab_->attach(this);
    observingLab_ = true;

    // Create and display a build progress indicator if required
    updateProgress();

    pScrollLeft_
        = new MachGuiBufferScrollButton(this, Gui::Coord(), pIcons_, MachGuiBufferScrollButton::LEFT, pInGameScreen);
    pScrollRight_
        = new MachGuiBufferScrollButton(this, Gui::Coord(), pIcons_, MachGuiBufferScrollButton::RIGHT, pInGameScreen);

    // As for the production bank: the queue between the two buttons that scroll it,
    // each keeping the size it was drawn at and sitting against the top of the row.
    auto pRow = std::make_unique<GuiGridLayout>();
    pRow->add(pScrollLeft_, 0, 0, Gui::AlignTop);
    pRow->add(pIcons_, 0, 1, Gui::AlignTop);
    pRow->add(pScrollRight_, 0, 2, Gui::AlignTop);
    setLayout(std::move(pRow));

    updateQueueIcons();

    TEST_INVARIANT;
}

/* /////////////////////////////////////////////// destructor /////////////////////////////////////////////////// */

MachHWResearchBank::~MachHWResearchBank()
{
    TEST_INVARIANT;

    // Cease observing the factory
    if (observingLab_)
        pHardwareLab_->detach(this);
}

/* ////////////////////////////////////////////////////////////////////////////////////////////////////////////// */

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

void MachHWResearchBank::CLASS_INVARIANT
{
    INVARIANT(this != nullptr);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

void MachHWResearchBank::updateQueueIcons()
{
    pIcons_->updateIcons();
    updateProgress();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

void MachHWResearchBank::updateProgress()
{
    // If the hw lab is researching, we'll need a progress bar
    MachLogResearchItem* pCurrentItem;
    if (pHardwareLab_->currentlyResearching(&pCurrentItem))
    {
        // Sets its current level
        double percentComplete = 100.0
            * (double(pCurrentItem->amountResearched(pHardwareLab_->race())) / double(pCurrentItem->researchCost()));

        pIcons_->updateProgress(percentComplete);
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

MachLogHardwareLab& MachHWResearchBank::hardwareLab()
{
    PRE(pHardwareLab_ != nullptr);

    return *pHardwareLab_;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// virtual
void MachHWResearchBank::domainDeleted(W4dDomain*)
{
    // Do nothing
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// virtual
bool MachHWResearchBank::beNotified(W4dSubject*, W4dSubject::NotificationEvent event, int clientData)
{
    // Since we only ever observe the factory, it must be the subject.
    switch (event)
    {
        case W4dSubject::DELETED:
            {
                observingLab_ = false;
                break;
            }

        case W4dSubject::CLIENT_SPECIFIC:
            {
                switch (clientData)
                {
                    case MachLog::HW_RESEARCH_COMPLETE:
                        {
                            // Update the research queue icon display
                            updateQueueIcons();
                            break;
                        }
                }
                break;
            }
    }

    return observingLab_;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// static
size_t MachHWResearchBank::reqWidth()
{
    return (
        MachGuiBufferScrollButton::width() + MachHWResearchBankIcons::reqWidth() + MachGuiBufferScrollButton::width());
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// static
size_t MachHWResearchBank::reqHeight()
{
    // The bank holds the scroll buttons as well as the queue, and the two are not the
    // same height at every interface scale: the queue icons carry a progress bar whose
    // thin bands do not grow at the rate the art does.
    return std::max(MachHWResearchBankIcons::reqHeight(), MachGuiBufferScrollButton::height());
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

std::ostream& operator<<(std::ostream& o, const MachHWResearchBank& t)
{

    o << "MachHWResearchBank " << static_cast<const void*>(&t) << " start" << std::endl;
    o << "MachHWResearchBank " << static_cast<const void*>(&t) << " end" << std::endl;

    return o;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

/* End *************************************************/
