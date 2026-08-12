/*
 * P R O D B A N K . C P P
 * (c) Charybdis Limited, 1997. All Rights Reserved
 */

//  Definitions of non-inline non-template methods and global functions

#include "machgui/ProductionBank.hpp"
#include "machgui/BufferScrollButton.hpp"
#include "machgui/ProductionIcons.hpp"
#include "machgui/gui.hpp"
#include "machgui/InGameScreen.hpp"
#include "machlog/World/MachLog.hpp"
#include "machlog/Actors/Machine.hpp"
#include "machlog/Actors/Factory.hpp"
#include "gui/gui.hpp"
#include "gui/Layout.hpp"
#include "device/ButtonEvent.hpp"

#include <algorithm>

/* ////////////////////////////////////////////// constructor /////////////////////////////////////////////////// */

MachProductionBank::MachProductionBank(
    GuiDisplayable* pParent,
    const Gui::Boundary& relativeBoundary,
    MachLogFactory* pFactory,
    MachInGameScreen* pInGameScreen)
    : GuiContainer(pParent, relativeBoundary, GuiDisplayable::LAYER3)
    , pFactory_(pFactory)
    , pIcons_(nullptr)
    , observingFactory_(false)
{
    // Construct the icon sequence depicting the queue
    pIcons_ = new MachProductionIcons(
        this,
        Gui::Box(Gui::Coord(), MachProductionIcons::width(), MachProductionIcons::height()),
        pFactory,
        pInGameScreen);

    // Become an observer of the factory
    pFactory_->attach(this);
    observingFactory_ = true;

    // Create and display a build progress indicator if required
    updateProgress();

    pScrollLeft_
        = new MachGuiBufferScrollButton(this, Gui::Coord(), pIcons_, MachGuiBufferScrollButton::LEFT, pInGameScreen);
    pScrollRight_
        = new MachGuiBufferScrollButton(this, Gui::Coord(), pIcons_, MachGuiBufferScrollButton::RIGHT, pInGameScreen);

    // The queue between the two buttons that scroll it, each keeping the size it was
    // drawn at and sitting against the top of the row, since a bank is as tall as the
    // tallest of the three and the other two have nothing to do with the rest.
    auto pRow = std::make_unique<GuiGridLayout>();
    pRow->add(pScrollLeft_, 0, 0, Gui::AlignTop);
    pRow->add(pIcons_, 0, 1, Gui::AlignTop);
    pRow->add(pScrollRight_, 0, 2, Gui::AlignTop);
    setLayout(std::move(pRow));

    updateQueueIcons();

    TEST_INVARIANT;
}

/* /////////////////////////////////////////////// destructor /////////////////////////////////////////////////// */

MachProductionBank::~MachProductionBank()
{
    TEST_INVARIANT;

    // Cease observing the factory
    if (observingFactory_)
        pFactory_->detach(this);
}

/* ////////////////////////////////////////////////////////////////////////////////////////////////////////////// */

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

void MachProductionBank::CLASS_INVARIANT
{
    INVARIANT(this != nullptr);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

void MachProductionBank::updateQueueIcons()
{
    pIcons_->updateIcons();
    updateProgress();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

void MachProductionBank::updateProgress()
{
    // If the factory is building, we'll need a progress bar
    MachLog::ObjectType objectType;
    int subType;
    MachLogMachine::Level hwLevel;
    MachLogMachine::Level swLevel;
    MachPhys::WeaponCombo wc;

    // NB the arguments are for return value, passed by non-const reference.
    if (pFactory_->currentlyBuilding())
    {
        pIcons_->updateProgress(pFactory_->percentComplete());
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

MachLogFactory& MachProductionBank::factory()
{
    return *pFactory_;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// virtual
void MachProductionBank::domainDeleted(W4dDomain*)
{
    // Do nothing
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// static
size_t MachProductionBank::width()
{
    return (MachGuiBufferScrollButton::width() + MachProductionIcons::width() + MachGuiBufferScrollButton::width());
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// static
size_t MachProductionBank::height()
{
    // The bank holds the scroll buttons as well as the queue, and the two are not the
    // same height at every interface scale: the queue icons carry a progress bar whose
    // thin bands do not grow at the rate the art does.
    return std::max(MachProductionIcons::height(), MachGuiBufferScrollButton::height());
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// virtual
bool MachProductionBank::beNotified(W4dSubject*, W4dSubject::NotificationEvent event, int clientData)
{
    // Since we only ever observe the factory, it must be the subject.
    switch (event)
    {
        case W4dSubject::DELETED:
            {
                observingFactory_ = false;
                break;
            }

        case W4dSubject::CLIENT_SPECIFIC:
            {
                switch (clientData)
                {
                    case MachLog::MACHINE_BUILT:
                        {
                            // Update the production queue icon display
                            updateQueueIcons();
                            break;
                        }
                }
                break;
            }
    }

    return observingFactory_;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

std::ostream& operator<<(std::ostream& o, const MachProductionBank& t)
{

    o << "MachProductionBank " << static_cast<const void*>(&t) << " start" << std::endl;
    o << "MachProductionBank " << static_cast<const void*>(&t) << " end" << std::endl;

    return o;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//////
// ************************************** Header and Code for MachGuiBufferScrollButton ********************************
//////

// ************************************************************************************************************** //

/* End PRODBANK.CPP *************************************************/
