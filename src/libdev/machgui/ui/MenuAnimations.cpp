#include "machgui/ui/MenuAnimations.hpp"

#include "ani/AniSmacker.hpp"
#include "render/Device.hpp"

namespace MachGui
{

MenuAnimations::MenuAnimations() = default;

MenuAnimations::~MenuAnimations() = default;

void MenuAnimations::add(AniSmacker* animation)
{
    PRE(animation);
    animations_.push_back(std::unique_ptr<AniSmacker>(animation));
}

void MenuAnimations::clear()
{
    animations_.clear();
}

void MenuAnimations::play()
{
    for (const std::unique_ptr<AniSmacker>& animation : animations_)
    {
        animation->playNextFrame(RenDevice::current());
        if (animation->isFinished())
            animation->rewind();
    }
}

} // namespace MachGui
