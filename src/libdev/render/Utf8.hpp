#pragma once

#include <cstddef>
#include <string_view>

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

// Decodes the UTF-8 character beginning at pos and advances pos past it. pos must address
// a byte within text.
//
// Anything that is not well-formed - a truncated sequence, a missing continuation byte, an
// overlong encoding, or bytes spelling something isCodepoint() rejects - yields
// ReplacementCharacter and advances a single byte. A malformed string therefore degrades
// into replacement characters instead of hanging or reading past the end.
char32_t nextCodepoint(std::string_view text, std::size_t& pos);

} // namespace Ren::Unicode
