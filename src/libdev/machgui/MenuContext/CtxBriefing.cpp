/*
 * C T X B R I E F . C P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

//  Definitions of non-inline non-template methods and global functions
//

#include "machgui/MenuContext/CtxBriefing.hpp"
#include "machgui/ui/MenuButton.hpp"
#include "machgui/ui/MenuText.hpp"
#include "machgui/ui/ScrollableText.hpp"
#include "machgui/StartupScreens.hpp"
#include "machgui/db/DbTextData.hpp"
#include "machgui/db/DbScenario.hpp"
#include "machgui/db/DbPlayerScenario.hpp"
#include "machgui/db/DbPlayer.hpp"
#include "machgui/db/Database.hpp"
#include "machgui/gui.hpp"
#include "machlog/World/DatabaseHandler.hpp"
#include "machlog/Races.hpp"
#include "machgui/internal/strings.hpp"
#include "gui/Image.hpp"
#include "ani/AniSmacker.hpp"
#include "ani/AniSmackerRegular.hpp"
#include "sound/Mixer.hpp"
#include "sound/SampleParameters.hpp"
#include "sound/WaveformId.hpp"
#include "render/Device.hpp"
#include "render/Display.hpp"
#include "device/CD.hpp"
#include "gui/Manager.hpp"
#include <algorithm>

MachGuiCtxBriefing::MachGuiCtxBriefing(MachGuiStartupScreens* pStartupScreens)
    : MachGui::GameMenuContext("sk", pStartupScreens)
    , pBriefImage_(nullptr)
{
    const MachGui::MenuScreen cancelScreen = pStartupScreens->currentContext() == MachGui::CTX_IGBRIEFING
        ? MachGui::CTX_INGAMEOP : MachGui::CTX_SCENARIO;
    pOkBtn_ = new MachGuiMenuButton(
        pStartupScreens,
        Gui::Box(131, 363, 301, 401) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_OK,
        [this] { startGame(); });
    MachGuiMenuButton* pCancelBtn = new MachGuiMenuButton(
        pStartupScreens,
        Gui::Box(132, 416, 301, 453) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_CANCEL,
        open(cancelScreen));
    pHintsBtn_ = new MachGuiMenuButton(
        pStartupScreens,
        Gui::Box(357, 363, 526, 401) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_HINTS,
        [this] { displayHints(); });
    pObjectiveBtn_ = new MachGuiMenuButton(
        pStartupScreens,
        Gui::Box(356, 416, 526, 453) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_OBJECTIVES,
        [this] { displayObjectives(); });

    pCancelBtn->escapeControl(true);
    setKeyActions([this] { startGame(); }, open(cancelScreen));

    pTextInfo_ = MachGuiScrollableText::createWithScrollBar(
        pStartupScreens, Gui::Box(23, 21, 305, 336), { .gap = 1 });

    displayObjectives();
    displayBriefingImage();
    playBriefingVoicemail();

    TEST_INVARIANT;
}

MachGuiCtxBriefing::~MachGuiCtxBriefing()
{
    stopPlayingBriefingVoicemail();
    TEST_INVARIANT;
}

void MachGuiCtxBriefing::CLASS_INVARIANT
{
    INVARIANT(this != nullptr);
}

std::ostream& operator<<(std::ostream& o, const MachGuiCtxBriefing& t)
{

    o << "MachGuiCtxBriefing " << static_cast<const void*>(&t) << " start" << std::endl;
    o << "MachGuiCtxBriefing " << static_cast<const void*>(&t) << " end" << std::endl;

    return o;
}

// virtual
void MachGuiCtxBriefing::update()
{
    animations_.update();
}

void MachGuiCtxBriefing::displayObjectives()
{
    // Disable the objective button, enable hints button if hints are available.
    pObjectiveBtn_->setEnabled(false);

    MachGuiDbPlayerScenario* pPlayerScenario = nullptr;

    if (MachGuiDatabase::instance().currentPlayer().hasPlayed(
            MachGuiDatabase::instance().currentScenario(),
            &pPlayerScenario))
    {
        pHintsBtn_->setEnabled(true);

        if (pObjectiveBtn_->isFocusControl())
        {
            GuiManager::instance().setFocus(pHintsBtn_);
        }
    }
    else
    {
        pHintsBtn_->setEnabled(false);

        if (pObjectiveBtn_->isFocusControl())
        {
            GuiManager::instance().setFocus(pOkBtn_);
        }
    }

    std::string objectiveAndTaskText;
    // Display of objective info.
    const MachGuiDbTextData& textData = MachGuiDatabase::instance().currentScenario().textData();
    if (textData.nObjectives())
    {
        objectiveAndTaskText = textData.objectiveText(0);
    }

    GuiResourceString taskHeading(IDS_TASKS);
    GuiResourceString taskCompleted(IDS_COMPLETEDTASK);

    if (pStartupScreens_->currentContext() == MachGuiStartupScreens::CTX_BRIEFING)
    {
        // Display task info before game has started
        for (int index = 0; index < textData.nTasks(); ++index)
        {
            if (MachLogRaces::instance().databaseHandler().taskStartsAvailable(index))
            {
                if (index == 0)
                {
                    objectiveAndTaskText += "\n<w>";
                    objectiveAndTaskText += taskHeading.asString() + "\n";
                }
                objectiveAndTaskText += "\n";
                objectiveAndTaskText += textData.taskText(index);
            }
        }
    }
    else
    {
        // Display task info after game has started
        for (int index = 0; index < textData.nTasks(); ++index)
        {
            if (MachLogRaces::instance().databaseHandler().taskIsAvailable(index))
            {
                if (index == 0)
                {
                    objectiveAndTaskText += "\n<w>";
                    objectiveAndTaskText += taskHeading.asString() + "\n";
                }

                objectiveAndTaskText += "\n";
                objectiveAndTaskText += textData.taskText(index);

                if (MachLogRaces::instance().databaseHandler().taskIsComplete(index))
                {
                    objectiveAndTaskText += "<w>";
                    objectiveAndTaskText += taskCompleted.asString() + "\n";
                }
            }
        }
    }

    pTextInfo_->setText(objectiveAndTaskText);
}

void MachGuiCtxBriefing::displayHints()
{
    pHintsBtn_->setEnabled(false);
    pObjectiveBtn_->setEnabled(true);

    if (pHintsBtn_->isFocusControl())
    {
        GuiManager::instance().setFocus(pObjectiveBtn_);
    }

    const MachGuiDbTextData& textData = MachGuiDatabase::instance().currentScenario().textData();
    pTextInfo_->setText(textData.hintText());
}

// virtual
void MachGuiCtxBriefing::startGame()
{
    stopPlayingBriefingVoicemail();
#ifdef DEMO
    constexpr auto startScreen = MachGui::CTX_GAME;
#else
    constexpr auto startScreen = MachGui::CTX_ENTRYFLIC;
#endif
    navigate(pStartupScreens_->currentContext() == MachGui::CTX_IGBRIEFING ? MachGui::CTX_BACKTOGAME : startScreen, false);
}

void MachGuiCtxBriefing::displayBriefingImage()
{
    if (pBriefImage_)
    {
        delete pBriefImage_;
        pBriefImage_ = nullptr;
    }
    pStartupScreens_->clearAllSmackerAnimations();
    const std::string& briefPath = MachGuiDatabase::instance().currentScenario().briefingPicture();
    SysPathName briefPicture(briefPath);
    WAYNE_STREAM("MachGuiCtxScenario::updateSelectedScenario brief filename: " << briefPicture << std::endl);

    if (! briefPicture.existsAsFile())
    {
        briefPicture = SysPathName("gui/menu/cdb.smk");
    }

    if (briefPicture.existsAsFile())
    {
        const Gui::Coord animationCoord = Gui::Coord(355, 56) * MachGui::menuScaleFactor();
        if (briefPicture.extension() == "smk")
        {
            // File is smacker file
            const auto& topLeft = getBackdropTopLeft();
            AniSmacker* pSmackerAnimation = new AniSmackerRegular(
                briefPicture,
                animationCoord.x() + topLeft.second,
                animationCoord.y() + topLeft.first);
            pSmackerAnimation->setScaleFactor(MachGui::menuScaleFactor());
            pStartupScreens_->addSmackerAnimation(pSmackerAnimation);
        }
        else if (briefPicture.extension() == "bmp")
        {
            // File is a bitmap
            pBriefImage_ = new GuiImage(
                pStartupScreens_,
                animationCoord,
                MachGui::getScaledImage(briefPath, MachGui::menuScaleFactor()));
        }
    }
}

void MachGuiCtxBriefing::playBriefingVoicemail()
{
    stopPlayingBriefingVoicemail();

    const MachGuiDbTextData& textData = MachGuiDatabase::instance().currentScenario().textData();
    if (textData.nObjectives())
    {
        if (textData.hasobjectiveVoicemail(0))
        {
            Snd::LoopCount loopCount = 0; // infinite loop
            std::string voicemail = textData.objectiveVoicemail(0);
            std::transform(voicemail.begin(), voicemail.end(), voicemail.begin(), ::tolower);
            SndSampleParameters voicemailParameters(SndWaveformId(voicemail), loopCount);

            briefVoicemail_ = SndMixer::instance().playSample(voicemailParameters);
        }
    }
}

void MachGuiCtxBriefing::stopPlayingBriefingVoicemail()
{
    if (briefVoicemail_.has_value())
    {
        if (SndMixer::instance().isActive(briefVoicemail_.value()))
            SndMixer::instance().stopSample(briefVoicemail_.value());

        SndMixer::instance().freeSampleResources(briefVoicemail_.value());
        briefVoicemail_.reset();
    }
}

/* End CTXBRIEF.CPP *************************************************/
