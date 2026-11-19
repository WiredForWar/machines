#pragma once

namespace MachGui
{

enum MenuScreen
{
    CTX_LEGALSCREEN,
    CTX_DEMO,
    CTX_PROBEACCLAIMLOGO,
    CTX_CHARYBDISLOGO,
    CTX_INTROANIMATION,
    // Standard contexts
    CTX_MAINMENU,
    CTX_SINGLEPLAYER,
    CTX_CAMPAIGN,
    CTX_VICTORY,
    CTX_DEFEAT,
    CTX_MULTIPLAYER,
    CTX_JOIN,
    CTX_IMREADY,
    CTX_OPTIONS,
    CTX_IGOPTIONS,
    CTX_INGAMEOP,
    CTX_HOTKEYS,
    CTX_SAVE,
    CTX_IGLOAD,
    CTX_LOAD,
    CTX_BRIEFING,
    CTX_IGBRIEFING,
    CTX_DEBRIEFING, // Switches to one of the 3 debriefing contexts below
    CTX_CADEBRIEFING, // Campaign debrief
    CTX_SKDEBRIEFING, // Skirmish debrief
    CTX_MPDEBRIEFING, // Multiplayer debrief
    CTX_SCENARIO,
    CTX_SKIRMISH,
    CTX_SETTINGS,
    CTX_LOADINGEXE, // Initial context to indicate that exe is loading
    CTX_VICTORYFLIC, // Flic played when you win
    CTX_DEFEATFLIC, // Flic played when you lose
    CTX_ENTRYFLIC, // Flic played just before the game starts
    CTX_CASTATISTICS, // Campaign statistics
    CTX_SKSTATISTICS, // Skirmish statistics
    CTX_MPSTATISTICS, // Multi-player statistics
    CTX_POSTLOADINGANIMATION, // Short animation played just after preload
    // Special contexts
    CTX_FINISH,
    CTX_GAME,
    CTX_MULTI_GAME,
    CTX_SKIRMISH_GAME,
    CTX_BACKTOGAME,
    CTX_TRANSITION,
    CTX_TRANSITIONEND,
    // Context specifically for Demo version of game
    CTX_SPLASH1, // Splash screen for Demo
    CTX_SPLASH2, //   "      "      "    "
    // New context, added here so file could be cheated
    CTX_CAINGAMEOPTIONS, // Campaign ingame options screen
    CTX_SKINGAMEOPTIONS, // Skirmish ingame options screen
    CTX_MPINGAMEOPTIONS // Multiplayer ingame options screen
};

} // namespace MachGui
