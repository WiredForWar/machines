#include "machgui/ActorSelection.hpp"

#include "machlog/Actors/Actor.hpp"

#include <algorithm>
#include <utility>

MachGuiActorSelection::MachGuiActorSelection(ChangeHandler onChange)
    : onChange_(std::move(onChange))
{
    actors_.reserve(64);
}

MachGuiActorSelection::~MachGuiActorSelection()
{
    clearActors();
}

MachActor* MachGuiActorSelection::singleActor() const
{
    return actors_.size() == 1 ? actors_.front() : nullptr;
}

bool MachGuiActorSelection::contains(const MachActor& actor) const
{
    // The world can hide the selection marker while the actor is embodied or dying.
    return std::find(actors_.begin(), actors_.end(), &actor) != actors_.end();
}

void MachGuiActorSelection::add(ActorView actors)
{
    for (MachActor* pActor : actors)
    {
        ASSERT(!contains(*pActor), "Actor already selected");
        actors_.push_back(pActor);
        pActor->selectionState(MachLog::SELECTED);
        pActor->attach(this);
    }

    onChange_(Change::Added, actors);
}

void MachGuiActorSelection::remove(MachActor* pActor)
{
    pActor->detach(this);
    eraseActor(pActor);
    onChange_(Change::RemovedActor, {});
}

void MachGuiActorSelection::remove(const Actors& actors)
{
    if (&actors == &actors_)
    {
        clearActors();
    }
    else
    {
        for (MachActor* pActor : actors)
        {
            pActor->detach(this);
            eraseActor(pActor);
        }
    }
    onChange_(Change::RemovedGroup, {});
}

void MachGuiActorSelection::clear()
{
    clearActors();
    onChange_(Change::Cleared, {});
}

void MachGuiActorSelection::eraseActor(MachActor* pActor)
{
    const auto actor = std::find(actors_.begin(), actors_.end(), pActor);
    ASSERT(actor != actors_.end(), "Actor not selected");
    pActor->selectionState(MachLog::NOT_SELECTED);
    actors_.erase(actor);
}

void MachGuiActorSelection::clearActors()
{
    for (MachActor* pActor : actors_)
    {
        pActor->detach(this);
        pActor->selectionState(MachLog::NOT_SELECTED);
    }
    actors_.clear();
}

bool MachGuiActorSelection::beNotified(W4dSubject* pSubject, W4dSubject::NotificationEvent event, int clientData)
{
    if (event == W4dSubject::DELETED)
    {
        // The subject removes its observers after delivering the deletion notification.
        eraseActor(static_cast<MachActor*>(pSubject));
        onChange_(Change::ActorDeleted, {});
        return false;
    }

    if (event == W4dSubject::CLIENT_SPECIFIC)
    {
        switch (clientData)
        {
            case MachLog::TELEPORTED_OUT_OF_WORLD:
            case MachLog::ENTERED_WORLD:
            case MachLog::RACE_CHANGED:
            case MachLog::CHANGED_CAMOUFLAGE_STATUS:
            case MachLog::CHANGED_MINERALS_CARRIED:
                onChange_(Change::ActorAppearanceChanged, {});
                break;
            case MachLog::WEAPON_AVAILABILITY_CHANGED:
                onChange_(Change::WeaponAvailabilityChanged, {});
                break;
        }
    }

    return true;
}
