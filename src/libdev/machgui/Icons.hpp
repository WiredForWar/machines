#pragma once

#include <string>

namespace MachGui::Icon
{

// The symbols a bitmap font draws that are not letters of any script: the resource
// counters, the machines an APC is carrying, the movement arrows, the swatch standing for
// a race's colour, and the badge marking a scenario as completed.
//
// They are Private Use characters, so one can never collide with text: nothing else means
// U+E001, whereas the byte that used to carry it also spells a perfectly ordinary
// character in half the world's encodings. Which cell of which atlas holds each is the
// font manifest's business, and a font that has not been given one simply lacks the icon
// rather than drawing whatever happens to sit at that index.
//
// The numbers are arbitrary but not free to change: the manifests name them.

inline constexpr char32_t Armour{0xE000};
inline constexpr char32_t Bmu{0xE001};
inline constexpr char32_t BmuMined{0xE002};
inline constexpr char32_t Health{0xE003};
inline constexpr char32_t Research{0xE004};

// The machines an APC is carrying, listed between the two brackets. One symbol covers
// every machine that is neither an administrator nor an aggressor, and the ones past the
// tenth are stood for by an ellipsis, which is an ordinary character and needs no icon.
inline constexpr char32_t ApcAdministrator{0xE010};
inline constexpr char32_t ApcAggressor{0xE011};
inline constexpr char32_t ApcCivilian{0xE012};
inline constexpr char32_t ApcListStart{0xE013};
inline constexpr char32_t ApcListEnd{0xE014};

inline constexpr char32_t ArrowUp{0xE020};
inline constexpr char32_t ArrowDown{0xE021};
inline constexpr char32_t ArrowLeft{0xE022};
inline constexpr char32_t ArrowRight{0xE023};

inline constexpr char32_t RaceRed{0xE030};
inline constexpr char32_t RaceGreen{0xE031};
inline constexpr char32_t RaceBlue{0xE032};
inline constexpr char32_t RaceYellow{0xE033};

inline constexpr char32_t Completed{0xE040};

// The UTF-8 for an icon, for the many callers that build a line of text out of one and a
// number.
std::string text(char32_t icon);

} // namespace MachGui::Icon
