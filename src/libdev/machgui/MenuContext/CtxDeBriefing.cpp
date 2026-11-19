/*
 * C T X D E B R F . C P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

//  Definitions of non-inline non-template methods and global functions

#include "network/Network.hpp"
#include "machgui/MenuContext/CtxDeBriefing.hpp"

#include "machgui/ui/MenuAnimations.hpp"
#include "gui/ResourceString.hpp"
#include "gui/Root.hpp"
#include "machgui/ui/MenuButton.hpp"
#include "machgui/db/Database.hpp"
#include "machgui/db/DbScenario.hpp"
#include "machgui/InGameScreen.hpp"
#include "machgui/ui/ScrollableText.hpp"
#include "machgui/db/DbTextData.hpp"
#include "machlog/Races.hpp"
#include "machlog/World/DatabaseHandler.hpp"
#include "machlog/GameSession.hpp"
#include "machgui/internal/strings.hpp"
#include "system/PathName.hpp"
#include "gui/Image.hpp"
#include "sound/WaveformId.hpp"
#include "sound/SampleParameters.hpp"
#include "ani/AniSmacker.hpp"
#include "ani/AniSmackerRegular.hpp"
#include "system/PathName.hpp"
#include "render/Device.hpp"
#include "render/Display.hpp"
#include "gui/Manager.hpp"

namespace CtxDeBriefingImpl
{
namespace
{

// The picture a skirmish ends on, one per race, won and lost.
const std::string& victoryPicture(MachPhys::Race race)
{
    PRE(race < MachPhys::N_RACES);

    static const std::string pictures[MachPhys::N_RACES] = {
        "flics/gui/v&d/vicr.bmp",
        "flics/gui/v&d/vicb.bmp",
        "flics/gui/v&d/vicg.bmp",
        "flics/gui/v&d/vicy.bmp",
    };

    return pictures[race];
}

const std::string& defeatPicture(MachPhys::Race race)
{
    PRE(race < MachPhys::N_RACES);

    static const std::string pictures[MachPhys::N_RACES] = {
        "flics/gui/v&d/defr.bmp",
        "flics/gui/v&d/defb.bmp",
        "flics/gui/v&d/defg.bmp",
        "flics/gui/v&d/defy.bmp",
    };

    return pictures[race];
}

}
}

MachGuiCtxDeBriefing::MachGuiCtxDeBriefing(
    GuiRoot* pMenuRoot,
    MachGui::MenuNavigation& navigation,
    MachGui::MenuAnimations& media,
    MachInGameScreen& gameView,
    MachGui::GameType gameType,
    MachGui::GameMenuActions gameActions,
    Action finishLobby)
    : MachGui::GameMenuContext("sj", pMenuRoot, navigation)
    , pDebriefImage_(nullptr)
    , media_(media)
    , gameView_(gameView)
    , gameType_(gameType)
    , gameActions_(std::move(gameActions))
    , finishLobby_(std::move(finishLobby))
{
    // Create menu buttons. Order of creation denotes TAB order.
    MachGuiMenuButton* pStatisticsButton = new MachGuiMenuButton(
        pMenuRoot,
        Gui::Box(87, 206, 279, 248) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_STATS,
        [this] { showStatistics(); });
    MachGuiMenuButton* pContinueButton;
    // display back to lobby on button for zone games.
    if (! NetNetwork::instance().isLobbiedGame())
        pContinueButton = new MachGuiMenuButton(
            pMenuRoot,
            Gui::Box(87, 310, 279, 353) * MachGui::menuScaleFactor(),
            IDS_MENUBTN_CONTINUE,
            [this] { leaveDebriefing(); });
    else
        pContinueButton = new MachGuiMenuButton(
            pMenuRoot,
            Gui::Box(87, 310, 279, 353) * MachGui::menuScaleFactor(),
            IDS_MENUBTN_BACK_TO_ZONE,
            [this] { leaveDebriefing(); });

    MachGuiMenuButton* pRestartButton = new MachGuiMenuButton(
        pMenuRoot,
        Gui::Box(87, 100, 279, 142) * MachGui::menuScaleFactor(),
        IDS_MENUBTN_RESTART,
        [this] { stopPlayingDeBriefingVoicemail(); gameActions_.restart(); });

    setKeyActions([this] { leaveDebriefing(); });

#ifdef DEMO
    pStatisticsButton->setEnabled(false);
    GuiManager::instance().setFocus(pContinueButton);
#endif

    if (currentMenu() == MachGui::CTX_MPDEBRIEFING)
        pRestartButton->setEnabled(false);

    displayDeBriefImage();

    MachGuiScrollableText* pTextInfo = MachGuiScrollableText::createWithScrollBar(
        pMenuRoot, Gui::Box(359, 265, 558, 426), { .gap = 1, .bottomInset = 1 });

    std::string winLoseText;
    // Display win/lose text...
    switch (gameView_.gameState())
    {
        case MachInGameScreen::WON:
            winLoseText = MachGuiDatabase::instance().currentScenario().textData().winText();
            break;
        case MachInGameScreen::LOST:
            winLoseText = MachGuiDatabase::instance().currentScenario().textData().loseText();
            break;
            DEFAULT_ASSERT_BAD_CASE(gameView_.gameState());
    }

    GuiResourceString taskHeading(IDS_TASKS);
    GuiResourceString taskCompleted(IDS_COMPLETEDTASK);
    GuiResourceString taskFailed(IDS_FAILEDTASK);
    const MachGuiDbTextData& textData = MachGuiDatabase::instance().currentScenario().textData();

    // Display task info, showing which tasks were completed
    for (int index = 0; index < textData.nTasks(); ++index)
    {
        if (MachLogRaces::instance().databaseHandler().taskIsAvailable(index))
        {
            if (index == 0)
            {
                winLoseText += "\n<w>";
                winLoseText += taskHeading.asString() + "\n";
            }

            winLoseText += "\n";
            winLoseText += textData.taskText(index);

            // Add "Failed" or "Completed" to task text
            winLoseText += "<w>";
            if (MachLogRaces::instance().databaseHandler().taskIsComplete(index))
            {
                winLoseText += taskCompleted.asString() + "\n";
            }
            else
            {
                winLoseText += taskFailed.asString() + "\n";
            }
        }
    }

    pTextInfo->setText(winLoseText);

    playDeBriefingVoicemail();

    // This might break the lobbying code - can't remember why I removed it - probably find out later :)
    //   string ct = lobby_.connectionType();
    //   MachLogNetwork::instance().terminateAndReset();
    //   lobby_.connectionType( ct );

    TEST_INVARIANT;
}

MachGuiCtxDeBriefing::~MachGuiCtxDeBriefing()
{
    TEST_INVARIANT;

    stopPlayingDeBriefingVoicemail();
}

void MachGuiCtxDeBriefing::CLASS_INVARIANT
{
    INVARIANT(this != nullptr);
}

std::ostream& operator<<(std::ostream& o, const MachGuiCtxDeBriefing& t)
{

    o << "MachGuiCtxDeBriefing " << static_cast<const void*>(&t) << " start" << std::endl;
    o << "MachGuiCtxDeBriefing " << static_cast<const void*>(&t) << " end" << std::endl;

    return o;
}

// virtual
void MachGuiCtxDeBriefing::update()
{
    animations_.update();
}

// virtual
void MachGuiCtxDeBriefing::showStatistics()
{
    using enum MachGui::MenuScreen;
    stopPlayingDeBriefingVoicemail();

    switch (currentMenu())
    {
        case CTX_CADEBRIEFING: navigate(CTX_CASTATISTICS); break;
        case CTX_SKDEBRIEFING: navigate(CTX_SKSTATISTICS); break;
        case CTX_MPDEBRIEFING: navigate(CTX_MPSTATISTICS); break;
        default: break;
    }
}

// virtual
void MachGuiCtxDeBriefing::leaveDebriefing()
{
    using enum MachGui::MenuScreen;
    const MachGui::MenuScreen screen = currentMenu();
    stopPlayingDeBriefingVoicemail();
    gameActions_.unload();

    if (NetNetwork::instance().isLobbiedGame())
    {
        MachLogGameSession::instance().end();
        finishLobby_();
        return;
    }

    switch (screen)
    {
        case CTX_CADEBRIEFING: navigate(CTX_SCENARIO); break;
        case CTX_SKDEBRIEFING: navigate(CTX_SKIRMISH); break;
        case CTX_MPDEBRIEFING: navigate(CTX_JOIN); break;
        default: break;
    }
}

void MachGuiCtxDeBriefing::displayDeBriefImage()
{
    if (pDebriefImage_)
    {
        delete pDebriefImage_;
        pDebriefImage_ = nullptr;
    }
    media_.clear();
    std::string debriefPath;

    // get either win or lose debrief picture
    switch (gameView_.gameState())
    {
        case MachInGameScreen::WON:
            if (gameType_ != MachGui::CAMPAIGNGAME)
            {
                debriefPath = CtxDeBriefingImpl::victoryPicture(MachLogRaces::instance().playerRace());
            }
            else
            {
                debriefPath = MachGuiDatabase::instance().currentScenario().debriefingPicture();
            }
            break;
        case MachInGameScreen::LOST:
            if (gameType_ != MachGui::CAMPAIGNGAME)
            {
                debriefPath = CtxDeBriefingImpl::defeatPicture(MachLogRaces::instance().playerRace());
            }
            else
            {
                debriefPath = MachGuiDatabase::instance().currentScenario().debriefingLosePicture();
            }
            break;
            DEFAULT_ASSERT_BAD_CASE(gameView_.gameState());
    }

    SysPathName debriefPicture(debriefPath);
    WAYNE_STREAM("MachGuiCtxScenario::updateSelectedScenario debrief filename: " << debriefPicture << std::endl);

    if (debriefPicture.existsAsFile())
    {
        const Gui::Coord animationCoord = Gui::Coord(359, 51) * MachGui::menuScaleFactor();
        if (debriefPicture.extension() == "smk")
        {
            // File is smacker file
            const auto& topLeft = getBackdropTopLeft();
            AniSmacker* pSmackerAnimation = new AniSmackerRegular(
                debriefPicture,
                animationCoord.x() + topLeft.second,
                animationCoord.y() + topLeft.first);
            pSmackerAnimation->setScaleFactor(MachGui::menuScaleFactor());
            media_.add(pSmackerAnimation);
        }
        else if (debriefPicture.extension() == "bmp")
        {
            // File is a bitmap
            pDebriefImage_ = new GuiImage(
                pMenuRoot_,
                animationCoord,
                MachGui::getScaledImage(debriefPath, MachGui::menuScaleFactor()));
        }
    }
}

void MachGuiCtxDeBriefing::playDeBriefingVoicemail()
{
    stopPlayingDeBriefingVoicemail();

    const MachGuiDbTextData& textData = MachGuiDatabase::instance().currentScenario().textData();

    switch (gameView_.gameState())
    {
        case MachInGameScreen::WON:
            if (textData.hasWinVoicemail())
            {
                Snd::LoopCount loopCount = 0; // infinite loop
                SndSampleParameters voicemailParameters(SndWaveformId(textData.winVoicemail()), loopCount);

                debriefVoicemail_ = SndMixer::instance().playSample(voicemailParameters);
            }
            break;
        case MachInGameScreen::LOST:
            if (textData.hasLoseVoicemail())
            {
                Snd::LoopCount loopCount = 0; // infinite loop
                SndSampleParameters voicemailParameters(SndWaveformId(textData.loseVoicemail()), loopCount);

                debriefVoicemail_ = SndMixer::instance().playSample(voicemailParameters);
            }
            break;
            DEFAULT_ASSERT_BAD_CASE(gameView_.gameState());
    }
}

void MachGuiCtxDeBriefing::stopPlayingDeBriefingVoicemail()
{
    if (debriefVoicemail_.has_value())
    {
        if (SndMixer::instance().isActive(debriefVoicemail_.value()))
            SndMixer::instance().stopSample(debriefVoicemail_.value());

        SndMixer::instance().freeSampleResources(debriefVoicemail_.value());
        debriefVoicemail_.reset();
    }
}

/* End CTXDEBRF.CPP *************************************************/
