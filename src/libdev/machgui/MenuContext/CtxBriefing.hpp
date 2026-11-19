/*
 * C T X B R I E F . H P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

/*
    MachGuiCtxBriefing

    A brief description of the class should go in here
*/

#ifndef _MACHGUI_CTXBRIEF_HPP
#define _MACHGUI_CTXBRIEF_HPP

#include "machgui/GameMenuContext.hpp"

#include "sound/Mixer.hpp"

#include <optional>

class MachGuiScrollableText;
class MachGuiMenuButton;
class GuiImage;

namespace MachGui
{
class MenuAnimations;
}

class MachGuiCtxBriefing : public MachGui::GameMenuContext
// Canonical form revoked
{
public:
    MachGuiCtxBriefing(
        GuiRoot* pMenuRoot,
        MachGui::MenuNavigation& navigation,
        MachGui::MenuAnimations& media);
    ~MachGuiCtxBriefing() override;

    void CLASS_INVARIANT;

    void update() override;



protected:
    void displayObjectives();
    void displayHints();

private:
    void startGame();

    friend std::ostream& operator<<(std::ostream& o, const MachGuiCtxBriefing& t);

    MachGuiCtxBriefing(const MachGuiCtxBriefing&) = delete;
    MachGuiCtxBriefing& operator=(const MachGuiCtxBriefing&) = delete;

    void displayBriefingImage();
    void playBriefingVoicemail();
    void stopPlayingBriefingVoicemail();

    // Data members...
    MachGuiScrollableText* pTextInfo_;
    MachGuiMenuButton* pHintsBtn_;
    MachGuiMenuButton* pObjectiveBtn_;
    MachGuiMenuButton* pOkBtn_;
    GuiImage* pBriefImage_;
    // The channel the briefing mail is playing on, while one is playing
    std::optional<SndSampleHandle> briefVoicemail_;
    MachGui::MenuAnimations& media_;
};

#endif

/* End CTXBRIEF.HPP *************************************************/
