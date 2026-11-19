#pragma once

#include "ctl/PtrVector.hpp"
#include "world4d/Subject/Observer.hpp"

#include <functional>
#include <span>

class MachActor;

class MachGuiActorSelection : private W4dObserver
{
public:
    using Actors = ctl_pvector<MachActor>;
    using ActorView = std::span<MachActor* const>;

    enum class Change
    {
        Added,
        RemovedActor,
        RemovedGroup,
        Cleared,
        ActorDeleted,
        ActorAppearanceChanged,
        WeaponAvailabilityChanged,
    };

    // Added actors are supplied for the duration of the callback.
    using ChangeHandler = std::function<void(Change, ActorView added)>;

    explicit MachGuiActorSelection(ChangeHandler onChange);
    ~MachGuiActorSelection();

    MachGuiActorSelection(const MachGuiActorSelection&) = delete;
    MachGuiActorSelection& operator=(const MachGuiActorSelection&) = delete;

    const Actors& actors() const { return actors_; }
    MachActor* singleActor() const;
    bool contains(const MachActor& actor) const;

    void add(ActorView actors);
    void remove(MachActor* pActor);
    void remove(const Actors& actors);
    void clear();

private:
    void eraseActor(MachActor* pActor);
    void clearActors();
    bool beNotified(W4dSubject* pSubject, W4dSubject::NotificationEvent event, int clientData) override;
    void domainDeleted(W4dDomain*) override { }

    Actors actors_;
    ChangeHandler onChange_;
};
