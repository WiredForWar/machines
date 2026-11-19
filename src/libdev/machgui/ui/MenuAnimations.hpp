#pragma once

#include <memory>
#include <vector>

class AniSmacker;

namespace MachGui
{

class MenuAnimations
{
public:
    MenuAnimations();
    ~MenuAnimations();

    void add(AniSmacker* animation);
    void clear();
    void play();

private:
    std::vector<std::unique_ptr<AniSmacker>> animations_;
};

} // namespace MachGui
