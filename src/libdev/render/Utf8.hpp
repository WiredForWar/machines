#pragma once

#include <string>
#include <string_view>

#include <cstddef>

namespace Ren::Unicode
{

// What a decoder yields for input it cannot make a character of.
inline constexpr char32_t ReplacementCharacter{0xFFFD};

// Whether a number names a character at all. Unicode stops at U+10FFFF, and a surrogate
// half carries no meaning outside the UTF-16 pair it belongs to.
constexpr bool isCodepoint(char32_t value)
{
    return value <= 0x10FFFF && (value < 0xD800 || value > 0xDFFF);
}

// Whether a character is one Unicode leaves for a private agreement to give a meaning to.
// This game's icons live there, which is what keeps them from colliding with text.
constexpr bool isPrivateUse(char32_t value)
{
    return value >= 0xE000 && value <= 0xF8FF;
}

// Decodes the UTF-8 character beginning at pos and advances pos past it. pos must address
// a byte within text.
//
// Anything that is not well-formed - a truncated sequence, a missing continuation byte, an
// overlong encoding, or bytes spelling something isCodepoint() rejects - yields
// ReplacementCharacter and advances a single byte. A malformed string therefore degrades
// into replacement characters instead of hanging or reading past the end.
char32_t nextCodepoint(std::string_view text, std::size_t& pos);

// Decodes the UTF-8 character ending just before pos and moves pos back to where it
// begins, so that walking a string backwards is the mirror of walking it forwards. pos must
// be within text or one past its end.
//
// Anything not well-formed yields ReplacementCharacter and moves pos back a single byte, on
// the same terms as nextCodepoint. A sequence is only accepted when it ends exactly where
// it was read from, so the two directions agree about every character in a valid string.
char32_t previousCodepoint(std::string_view text, std::size_t& pos);

// Appends the bytes that spell a character in UTF-8.
//
// A value isCodepoint() rejects is written as ReplacementCharacter rather than refused, so
// what comes out is always well-formed and a caller never has to handle a failure it has no
// answer for.
void appendUtf8(std::string& text, char32_t codepoint);

// One character on its own, for a caller with nothing to append to.
std::string toUtf8(char32_t codepoint);

} // namespace Ren::Unicode
