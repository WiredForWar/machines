/*
 * C T X D E B R F . H P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

/*
    MachGuiCtxDeBriefing

    A brief description of the class should go in here
*/

#ifndef _MACHGUI_CTXDEBRF_HPP
#define _MACHGUI_CTXDEBRF_HPP

#include "machgui/GameMenuContext.hpp"
#include "machgui/GameType.hpp"
#include "machgui/MenuContext/GameActions.hpp"

#include "sound/Mixer.hpp"

#include <optional>

class GuiImage;

class MachInGameScreen;
namespace MachGui
{
class MenuAnimations;
}

class MachGuiCtxDeBriefing : public MachGui::GameMenuContext
// Canonical form revoked
{
public:
    MachGuiCtxDeBriefing(
        GuiRoot* pMenuRoot,
        MachGui::MenuNavigation& navigation,
        MachGui::MenuAnimations& media,
        MachInGameScreen& gameView,
        MachGui::GameType gameType,
        MachGui::GameMenuActions gameActions,
        Action finishLobby);
    ~MachGuiCtxDeBriefing() override;

    void CLASS_INVARIANT;

    void update() override;



protected:
    void playDeBriefingVoicemail();
    void stopPlayingDeBriefingVoicemail();

private:
    void showStatistics();
    void leaveDebriefing();

    friend std::ostream& operator<<(std::ostream& o, const MachGuiCtxDeBriefing& t);

    MachGuiCtxDeBriefing(const MachGuiCtxDeBriefing&) = delete;
    MachGuiCtxDeBriefing& operator=(const MachGuiCtxDeBriefing&) = delete;

    void displayDeBriefImage();

    // Data members...
    GuiImage* pDebriefImage_;
    // The channel the debriefing mail is playing on, while one is playing
    std::optional<SndSampleHandle> debriefVoicemail_;
    MachGui::MenuAnimations& media_;
    MachInGameScreen& gameView_;
    MachGui::GameType gameType_;
    MachGui::GameMenuActions gameActions_;
    Action finishLobby_;
};

#endif

/* End CTXDEBRF.HPP *************************************************/
