/*
 * S T A R T U P . H P P
 * (c) Charybdis Limited, 1998. All Rights Reserved
 */

/*
    MachGuiStartupScreens

    A brief description of the class should go in here
*/

#ifndef _MACHINES_STARTUP_HPP
#define _MACHINES_STARTUP_HPP

#include "machgui/GameSetup.hpp"
#include "machgui/GameType.hpp"
#include "machgui/MenuContext/ButtonEvent.hpp"
#include "machgui/MenuContext/MenuScreen.hpp"
#include "machgui/MusicTrack.hpp"

#include "base/base.hpp"
#include "device/Keyboard.hpp"
#include "gui/Root.hpp"
#include "gui/ResourceString.hpp"
#include "ctl/PtrVector.hpp"
#include "machphys/machphys.hpp"
#include "utility/CallbackHandle.hpp"

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <variant>

class AfxResourceLib;
class MachGuiConsoleDropDown;
class MachGuiDispositionChangeNotifiable;
class MachGuiMessageBox;
class RenCursor2d;
class W4dSceneManager;
class MachInGameScreen;
class W4dRoot;
class GuiKeyEvent;
class AniSmacker;

class MachGuiMessageBroker;
class MachGuiAutoDeleteDisplayable;
class MachGuiDbSavedGame;
class MexTransform3d;
class GuiDisplayable;
class MachGuiDbScenario;

namespace MachGui
{

class GameLauncher;
class LobbySetup;
class MultiplayerSession;
class GameMenuContext;
class ProgressIndicator;

} // namespace MachGui

namespace System
{

class IConsole;

} // namespace System

class MachGuiStartupScreens : public GuiRoot
// Canonical form revoked
{
public:
    MachGuiStartupScreens(
        W4dSceneManager* pSceneManager, W4dRoot* pRoot, System::IConsole* console, IProgressReporter*);
    ~MachGuiStartupScreens() override;

    void setGuiViewport();

    void buttonAction(MachGui::ButtonEvent);
    void buttonAction(MachGui::ButtonEvent, const std::string& wavFile);

    void updateGui();
    void displayGui();

    void requestExit();
    bool finishApp();

    void loopCycle();

    // Called after a WM_ACTIVATE windows message
    void activate();

    // Get the bitmap that is forming the backdrop for all the buttons etc ( different backdrop
    // for each context ).
    // const GuiBitmap& backdrop() const;

    // Returns the ButtonEvent enum for the last menu button that was pressed.
    MachGui::ButtonEvent lastButtonEvent() const;

    // Switch mouse cursor on/off
    void cursorOn(bool);

    using Music = MachGui::MusicTrack;
    using enum Music;

    // Indicate what music you'd like to hear.
    void desiredCdTrack(Music);

    // Holdall for data setup by startup screens.
    MachGui::LobbySetup* lobbySetup();
    void selectCampaignScenario(MachGuiDbScenario& scenario);
    void setSkirmishSetup(const MachGui::SkirmishLaunch& setup);
    MachGui::MultiplayerSession& multiplayerSession();

    using Context = MachGui::MenuScreen;
    using enum Context;

    // Change to new context. Note that a context can refuse to give up focus if mandatory info is missing for example.
    void switchContext(Context);

    // Open a menu using its transition animation when enabled.
    void navigateTo(Context destination, bool animate);

    static void releaseCachedMemory();

    // Get the context that we are currently in.
    Context currentContext() const;

    // Go to the main menu without showing the intro screens, and stay there
    // rather than returning to them once the menu has been left alone.
    void skipIntroScreens();

    // Asks for a screenshot of the next frame, whichever of the game and the
    // menus is on screen when it comes. Named as asked, or numbered after the
    // shots already taken when no name is given; either way it goes in the
    // directory kept for them. A name worth passing is one
    // Gui::screenshotNameComplaint had nothing to say about.
    void requestScreenShot(std::string fileName = {});

    // Loads a planet's terrain with no scenario on it: ground, one race, and no
    // actors at all. Takes effect at the top of the next loop cycle, the way any
    // other change of gui root does.
    // PRE( gameType() == NOGAME );
    void requestBarePlanet(const std::string& planetName, MachPhys::Race);

    MachGuiMessageBroker& messageBroker();
    // PRE( pMessageBroker_ );

    // Register a gui displayable that is present only if the mouse if inside it's
    // boundary ( generally drop-down list boxes ). If the mouse moves outside
    // the boundary then it is automatically deleted.
    void registerAutoDeleteGuiElement(MachGuiAutoDeleteDisplayable*);
    void unregisterAutoDeleteGuiElement(MachGuiAutoDeleteDisplayable*);

    // Take the registered element away. It is destroyed at the top of the next
    // loop cycle, so that the call which asked for it to go can unwind first.
    void closeAutoDeleteGuiElement();

    struct MessageBoxActions
    {
        // An action returns false to leave the message box open.
        std::function<bool()> onOk{};
        std::function<bool()> onCancel{};
    };

    // Display a notice with one OK button.
    void displayMsgBox(uint stringResId);
    void displayMsgBox(uint stringResId, const GuiStrings&);
    void displayOKMsgBox(uint stringResId, MessageBoxActions actions);

    // Display a modal confirmation with OK/Cancel or Yes/No buttons.
    void displayMsgBox(uint stringResId, MessageBoxActions actions, bool yesNo = false);
    void displayMsgBox(uint stringResId, MessageBoxActions actions, const GuiStrings&);

    // Find out if message box is on the screen
    bool msgBoxIsBeingDisplayed() const;

    // Get at the ingame screen gui root.
    MachInGameScreen& inGameScreen();

    // Set/Get the type of game that is being played.
    using GameType = MachGui::GameType;
    using enum GameType;
    GameType gameType() const;
    void gameType(GameType);

    // Restart the game that is being played. This should NOT be called for Multiplayer games. A game must
    // be being played in order for this to work.
    void restartGame();
    // PRE( gameType_ != NOGAME );
    // PRE( gameType_ != MULTIGAME );

    // Unload the game that is currently being played. It is safe to call this method even if a game is
    // not being played.
    void unloadGame();
    // POST( gameType_ == NOGAME );

    // Load up a previously saved game.
    void loadSavedGame(MachGuiDbSavedGame*);
    // PRE( gameType_ == NOGAME );

    // Add smacker animation to list of smacker animations
    void addSmackerAnimation(AniSmacker* animation);
    // PRE( anim != NULL )

    // clears list of smacker files
    void clearAllSmackerAnimations();

    // plays any non full screen smacker animations associated with screen
    void playSmackerAnimations();

    // these will be called if there is a MachGuiSystemMessageHandler and the appropriate
    // network system message is isssued.
    bool handleHostMessage();
    bool handleDestroyPlayerMessage(const std::string&);
    bool handleSessionLostMessage();

    void toggleConsoleDropDown();
    void updateConsoleDropDown();

    // Directly set context_ to an in-game value without triggering the full switchContext() flow.
    // Used by console commands that load a game without going through the normal menu flow.
    void setContextForGame(Context context);

    void contextFinish();
    // the lobbying code exits in a special way hence the specific function.
    void contextFinishFromLobby();

    void reloadUiStrings();
    // Initialise the CD and sound volume to the values specified in the registry
    void initializeVolumes();
    void initializeCursorOptions();
    void initializeConsoleDropDown();

    // Withhold the focus from the menu while a message box is up.
    void messageBoxHasFocus(bool);

    // this is set to true when games are terminating due to loss of host
    // Slightly different flow (such as message boxes) are displayed.
    bool ignoreHostLostSystemMessage() const;
    void ignoreHostLostSystemMessage(bool);

protected:
    bool doHandleFocusNavigation(const GuiKeyEvent& e);

    void doDisplay() override;
    void update() override;
    bool doHandleRightClickEvent(const GuiMouseEvent&) override;
    void doBecomeRoot() override;
    void doBecomeNotRoot() override;

    void loopCycleInGame();
    void loopCycleStartupScreens();
    void loopCyclePlayingAnimation(); // When playing fullscreen flic

    // If startup screens has been in a particular context for too long ( e.g. legal screen )
    // then automatically switch context.
    void checkContextTimeout();

    void checkSwitchGuiRoot();

    void updateSound(const MexTransform3d& transf);

    // An appropriate ear position in global coords to use for updating 3d sound
    MexTransform3d earTransform() const;

    // Start playing a fullscreen smacker animation filename. Specify "fast" if you
    // want the animation to run at the fastest speed the CPU can go.
    void startPlayingAnimation(const SysPathName& filename, bool fast);
    void startPlayingAnimation(
        const SysPathName& filename,
        bool fast,
        bool frontBuffer,
        const Gui::Coord& pos,
        bool isCutscene = false);

    // Stop playing any smacker animation
    void stopPlayingAnimation();

    // Get the next frame of the smacker animation into the back buffer.
    void playAnimationFrame();

    // True if not playing an animation, or it has finished
    bool animationFinished();

    void prepareForAnimation();

    bool doHandleKeyEvent(const GuiKeyEvent& e) override;
    bool doHandleCharEvent(const DevButtonEvent& e) override;

    void updateCdAudio();

    // True while the game itself is on screen rather than a menu over it, which
    // is what decides between the two loop cycles and the two viewports.
    bool isGameContext() const;

    // Fill both of the display's buffers with black. Both, because each is put on
    // screen in turn and a buffer left alone still holds whatever was drawn into
    // it last; drawing twice across a swap is how the two come to agree.
    void clearBothBuffers();

    // When a game is won, returns the next scenario which should be selected
    MachGuiDbScenario* workOutWhichScenarioToDefaultTo();
    // PRE( MachGuiDatabase::instance().hasCurrentPlayer() );
    // PRE( MachGuiDatabase::instance().currentPlayer().nPlayerScenarios() != 0 );

private:
    MachGuiStartupScreens(const MachGuiStartupScreens&) = delete;
    MachGuiStartupScreens& operator=(const MachGuiStartupScreens&) = delete;
    bool operator==(const MachGuiStartupScreens&) = delete;

    void CLASS_INVARIANT;

    friend std::ostream& operator<<(std::ostream& o, const MachGuiStartupScreens& t);

    void initializeMultiplayerSession();
    void prepareMessageBox();
    void handleMessageBoxResponse(bool accepted);

    void contextAnimation();
    // void contextFinish();
    enum class RootChange
    {
        Menus,
        ResumeGame,
    };

    struct BarePlanetRequest
    {
        std::string name{};
        MachPhys::Race race{};
    };

    using RootChangeRequest = std::variant<
        std::monostate, RootChange, BarePlanetRequest, MachGui::CampaignLaunch, MachGui::SkirmishLaunch,
        MachGui::MultiplayerLaunch>;

    MachGui::GameLauncher gameLauncher();
    MachGui::ProgressIndicator prepareGameLaunch(bool showLoadingScreen);

    void contextGame(RootChangeRequest request);
    void switchGuiRootToBarePlanet(const BarePlanetRequest& request);
    void contextVictory();
    void contextDefeat();
    void contextLogo();

    // Change the logo image
    void changeLogoImage(std::string_view image);

    // The part of the window the menu is painted on. The rest of it is the black
    // border the menu is letterboxed within.
    Gui::Box menuArea();

    // Put the loading screen on both buffers, for a load to report progress over.
    void displayLoadingScreen();

    // Get the X & Y Coordinates of the Menu's BG Image Top Left Corner.
    int xMenuOffset();
    int yMenuOffset();

    static std::string getContextStrName(Context context);

    using SmackerAnims = ctl_pvector<AniSmacker>;

    // Data members...
    RenCursor2d* pMenuCursor_;
    W4dSceneManager* pSceneManager_;
    System::IConsole* console_{};
    Context context_;
    Context contextAfterFlic_;
    Context contextBeforeFlic_;
    GuiBitmap* pBackdrop_;
    MachInGameScreen* pInGameScreen_;
    RootChangeRequest pendingRootChange_{};
    bool finishApp_;
    bool skipIntroScreens_{};
    W4dRoot* pW4dRoot_;
    PhysAbsoluteTime contextTimer_;
    std::unique_ptr<AfxResourceLib> pStringResourceLib_; // The lib containing the app's string table
    AniSmacker* pPlayingSmacker_; // A currently playing smacker file. NULL if none
    Music playingCdTrack_; // Track number playing on audio cd. ( -1 for none )
    Music desiredCdTrack_; // Track number that should be playing on audio cd. ( -1 for none )
    PhysAbsoluteTime cdCheckTime_; // Only check cd once every 60 seconds
    bool endGame_;
    MachGui::ButtonEvent lastButtonEvent_;
    MachGuiMessageBox* pMsgBox_; // Displays a message box with OK or OK/Cancel buttons
    MessageBoxActions messageBoxActions_{};
    GameType gameType_;
    std::unique_ptr<MachGui::GameMenuContext> pCurrContext_{};
    MachGui::LobbySetup* pLobbySetup_;
    MachGuiDbScenario* pCampaignScenario_{};
    MachGui::SkirmishLaunch skirmishSetup_{};
    std::optional<BarePlanetRequest> activeBarePlanet_{};
    MachGuiMessageBroker* pMessageBroker_;
    MachGuiAutoDeleteDisplayable* pMustContainMouse_; // A gui displayable that is present only if the mouse if inside
                                                      // it's boundary ( generally drop-down list boxes )
    MachGuiAutoDeleteDisplayable* pPendingAutoDeleteClose_{};
    SmackerAnims smackerAnims_; // list of smacker animations to play
    GuiDisplayable* pCharFocus_; // Store the char focus whilst the message box is displayed
    bool isGamePaused_{};
    bool pendingScreenShot_{};
    std::string pendingScreenShotName_{};
    MachGuiDispositionChangeNotifiable* pDispositionNotifiable_;
    bool ignoreHostLostSystemMessage_;
    Utils::HandleWithTriggerUPtr soundVolumeHandle_;
    Utils::HandleWithTriggerUPtr musicVolumeHandle_;
    Utils::HandleWithTriggerUPtr selectionMarkerTypeHandle_;
    Utils::HandleWithTriggerUPtr consoleDropDownHandle_;
    std::unique_ptr<MachGuiConsoleDropDown> pConsoleDropDown_{};
    std::unique_ptr<MachGuiConsoleDropDown> pendingDropDownDelete_{};
    int consoleDropDownOffset_{};
};

#endif

/* End STARTUP.HPP **************************************************/
