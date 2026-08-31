#include <gtest/gtest.h>

#include "render/Utf8.hpp"

#include <algorithm>
#include <string>
#include <vector>

//////////////////////////////////////////////////////////////////////////////

namespace
{

std::vector<char32_t> decodeAll(std::string_view text)
{
    std::vector<char32_t> result;
    std::size_t pos{0};
    while (pos < text.size())
    {
        result.push_back(Ren::Unicode::nextCodepoint(text, pos));
    }

    return result;
}

} // namespace

using Ren::Unicode::ReplacementCharacter;

TEST(RenUtf8Tests, Ascii_DecodesOneBytePerCharacter)
{
    EXPECT_EQ(std::vector<char32_t>({ 'M', 'o', 'v', 'e' }), decodeAll("Move"));
    EXPECT_EQ(std::vector<char32_t>({}), decodeAll(""));

    std::size_t pos{0};
    EXPECT_EQ(U'A', Ren::Unicode::nextCodepoint("A", pos));
    EXPECT_EQ(1u, pos);
}

TEST(RenUtf8Tests, Ascii_CoversTheWholeRangeIncludingNul)
{
    std::size_t pos{0};
    EXPECT_EQ(U'\0', Ren::Unicode::nextCodepoint(std::string_view("\0", 1), pos));
    EXPECT_EQ(1u, pos);

    pos = 0;
    EXPECT_EQ(0x7Fu, Ren::Unicode::nextCodepoint("\x7f", pos));
    EXPECT_EQ(1u, pos);
}

TEST(RenUtf8Tests, TwoByteSequences_AreDecoded)
{
    // The German characters the translation needs.
    EXPECT_EQ(
        std::vector<char32_t>({ U'\u00c4', U'\u00d6', U'\u00dc', U'\u00e4', U'\u00f6', U'\u00fc', U'\u00df' }),
        decodeAll("\xc3\x84\xc3\x96\xc3\x9c\xc3\xa4\xc3\xb6\xc3\xbc\xc3\x9f"));

    std::size_t pos{0};
    EXPECT_EQ(U'\u00e4', Ren::Unicode::nextCodepoint("\xc3\xa4", pos));
    EXPECT_EQ(2u, pos);
}

TEST(RenUtf8Tests, ThreeByteSequences_AreDecoded)
{
    // The punctuation a cp1252 file used to spell in one byte.
    EXPECT_EQ(
        std::vector<char32_t>({ U'\u201a', U'\u2018', U'\u2013' }),
        decodeAll("\xe2\x80\x9a\xe2\x80\x98\xe2\x80\x93"));

    // Private Use, where the game's own symbols will live.
    std::size_t pos{0};
    EXPECT_EQ(0xE040u, Ren::Unicode::nextCodepoint("\xee\x81\x80", pos));
    EXPECT_EQ(3u, pos);
}

TEST(RenUtf8Tests, FourByteSequences_AreDecoded)
{
    std::size_t pos{0};
    EXPECT_EQ(0x1F600u, Ren::Unicode::nextCodepoint("\xf0\x9f\x98\x80", pos));
    EXPECT_EQ(4u, pos);

    pos = 0;
    EXPECT_EQ(0x10FFFFu, Ren::Unicode::nextCodepoint("\xf4\x8f\xbf\xbf", pos));
    EXPECT_EQ(4u, pos);
}

TEST(RenUtf8Tests, MixedText_KeepsItsCharacterCount)
{
    // Four characters in seven bytes.
    EXPECT_EQ(std::vector<char32_t>({ U'f', U'\u00fc', U'r', U'\u2013' }), decodeAll("f\xc3\xbcr\xe2\x80\x93"));
}

TEST(RenUtf8Tests, LoneContinuationByte_IsReplacedAndAdvancesOne)
{
    std::size_t pos{0};
    EXPECT_EQ(ReplacementCharacter, Ren::Unicode::nextCodepoint("\xa4", pos));
    EXPECT_EQ(1u, pos);
}

TEST(RenUtf8Tests, Latin1Bytes_AreEachReplaced)
{
    // What the German file used to hold: a bare 0xE4 for a-umlaut. It cannot decode, and
    // must not swallow the letter after it.
    EXPECT_EQ(std::vector<char32_t>({ U'f', ReplacementCharacter, U'r' }), decodeAll("f\xe4r"));
}

TEST(RenUtf8Tests, TruncatedSequence_IsReplacedAndAdvancesOne)
{
    std::size_t pos{0};
    EXPECT_EQ(ReplacementCharacter, Ren::Unicode::nextCodepoint("\xc3", pos));
    EXPECT_EQ(1u, pos);

    // A lead byte followed by something that is not a continuation.
    EXPECT_EQ(std::vector<char32_t>({ ReplacementCharacter, U'A' }), decodeAll("\xe2\x41"));
}

TEST(RenUtf8Tests, OverlongEncoding_IsRejected)
{
    // Two-byte and three-byte spellings of '/', which is one byte.
    EXPECT_EQ(std::vector<char32_t>({ ReplacementCharacter, ReplacementCharacter }), decodeAll("\xc0\xaf"));
    EXPECT_EQ(std::vector<char32_t>({ ReplacementCharacter, ReplacementCharacter, ReplacementCharacter }), decodeAll("\xe0\x80\xaf"));
}

TEST(RenUtf8Tests, SurrogateHalf_IsRejected)
{
    // U+D800 encoded as if it were an ordinary character.
    EXPECT_EQ(std::vector<char32_t>({ ReplacementCharacter, ReplacementCharacter, ReplacementCharacter }), decodeAll("\xed\xa0\x80"));
}

TEST(RenUtf8Tests, BeyondTheEncodableRange_IsRejected)
{
    // U+110000, one past the last codepoint.
    EXPECT_EQ(
        std::vector<char32_t>({ ReplacementCharacter, ReplacementCharacter, ReplacementCharacter, ReplacementCharacter }),
        decodeAll("\xf4\x90\x80\x80"));

    // 0xF5 upwards can only ever lead something out of range.
    std::size_t pos{0};
    EXPECT_EQ(ReplacementCharacter, Ren::Unicode::nextCodepoint("\xf5\x80\x80\x80", pos));
    EXPECT_EQ(1u, pos);
}

TEST(RenUtf8Tests, Decoding_AlwaysTerminates)
{
    // Every byte of a hostile string is consumed, whatever it holds.
    const std::string hostile("\xff\xfe\xc0\x80\xed\xa0\x80\xf8\x88\x80\x80\x80", 12);
    EXPECT_EQ(hostile.size(), decodeAll(hostile).size());
}

TEST(RenUtf8Tests, WalkingBackwards_MirrorsWalkingForwards)
{
    // "f", u dieresis, "r", en dash -- one, two, one and three bytes.
    const std::string text("f\xc3\xbcr\xe2\x80\x93");

    std::vector<char32_t> backwards;
    std::size_t pos{text.size()};
    while (pos > 0)
    {
        backwards.push_back(Ren::Unicode::previousCodepoint(text, pos));
    }

    std::vector<char32_t> forwards = decodeAll(text);
    std::reverse(forwards.begin(), forwards.end());

    EXPECT_EQ(forwards, backwards);
    EXPECT_EQ(0u, pos);
}

TEST(RenUtf8Tests, WalkingBackwards_StopsAtTheStart)
{
    std::size_t pos{0};
    EXPECT_EQ(ReplacementCharacter, Ren::Unicode::previousCodepoint("abc", pos));
    EXPECT_EQ(0u, pos);
}

TEST(RenUtf8Tests, WalkingBackwards_TakesOneByteOfWhatIsMalformed)
{
    // A run of continuation bytes with no lead in front of them. Each has to be given up
    // one at a time, or a backwards walk would never reach the start.
    const std::string text("\x80\x80\x80");

    std::size_t pos{text.size()};
    EXPECT_EQ(ReplacementCharacter, Ren::Unicode::previousCodepoint(text, pos));
    EXPECT_EQ(2u, pos);

    EXPECT_EQ(ReplacementCharacter, Ren::Unicode::previousCodepoint(text, pos));
    EXPECT_EQ(1u, pos);
}

TEST(RenUtf8Tests, WalkingBackwards_RefusesASequenceThatEndsElsewhere)
{
    // A truncated three-byte sequence followed by an ASCII byte. Reading back from the end
    // must not swallow the "A" into the sequence in front of it.
    const std::string text("\xe2\x80" "A");

    std::size_t pos{text.size()};
    EXPECT_EQ(U'A', Ren::Unicode::previousCodepoint(text, pos));
    EXPECT_EQ(2u, pos);
}

TEST(RenUtf8Tests, WalkingBackwards_AlwaysTerminates)
{
    const std::string hostile("\xff\xfe\xc0\x80\xed\xa0\x80\xf8\x88\x80\x80\x80", 12);

    std::size_t pos{hostile.size()};
    std::size_t characters{0};
    while (pos > 0)
    {
        Ren::Unicode::previousCodepoint(hostile, pos);
        ++characters;
        ASSERT_LE(characters, hostile.size());
    }

    EXPECT_EQ(hostile.size(), characters);
}

TEST(RenUtf8Tests, Encoding_UsesTheShortestSequenceForEachRange)
{
    EXPECT_EQ(std::string("A"), Ren::Unicode::toUtf8(U'A'));
    EXPECT_EQ(std::string("\xc3\xa4"), Ren::Unicode::toUtf8(0x00E4)); // a dieresis
    EXPECT_EQ(std::string("\xe2\x80\x94"), Ren::Unicode::toUtf8(0x2014)); // em dash
    EXPECT_EQ(std::string("\xf0\x9f\x92\xa1"), Ren::Unicode::toUtf8(0x1F4A1)); // a bulb

    // The boundaries the width changes at.
    EXPECT_EQ(1u, Ren::Unicode::toUtf8(0x7F).size());
    EXPECT_EQ(2u, Ren::Unicode::toUtf8(0x80).size());
    EXPECT_EQ(2u, Ren::Unicode::toUtf8(0x7FF).size());
    EXPECT_EQ(3u, Ren::Unicode::toUtf8(0x800).size());
    EXPECT_EQ(3u, Ren::Unicode::toUtf8(0xFFFF).size());
    EXPECT_EQ(4u, Ren::Unicode::toUtf8(0x10000).size());
    EXPECT_EQ(4u, Ren::Unicode::toUtf8(0x10FFFF).size());
}

TEST(RenUtf8Tests, Encoding_WritesNulAsOneByte)
{
    // Not a character anything draws, but a codepoint like any other: it must not come
    // out as the two-byte form that would let a C string carry it.
    EXPECT_EQ(std::string("\0", 1), Ren::Unicode::toUtf8(U'\0'));
}

TEST(RenUtf8Tests, Encoding_AppendsRatherThanReplaces)
{
    std::string text("cost ");
    Ren::Unicode::appendUtf8(text, 0xE001);
    text += "30";

    EXPECT_EQ(std::string("cost \xee\x80\x81") + "30", text);
}

TEST(RenUtf8Tests, PrivateUse_RoundTrips)
{
    // The icons live in the Private Use area, so what the encoder writes for one has to
    // decode back to the same character.
    for (const char32_t icon : { 0xE000, 0xE004, 0xE014, 0xE023, 0xE033, 0xE040 })
    {
        const std::string encoded = Ren::Unicode::toUtf8(icon);
        EXPECT_EQ(3u, encoded.size()) << static_cast<unsigned>(icon);

        std::size_t pos{0};
        EXPECT_EQ(icon, Ren::Unicode::nextCodepoint(encoded, pos))
            << static_cast<unsigned>(icon);
        EXPECT_EQ(encoded.size(), pos);
    }
}

TEST(RenUtf8Tests, Encoding_WhatIsNoCharacterBecomesTheReplacement)
{
    const std::string replacement = Ren::Unicode::toUtf8(ReplacementCharacter);

    EXPECT_EQ(replacement, Ren::Unicode::toUtf8(0xD800));
    EXPECT_EQ(replacement, Ren::Unicode::toUtf8(0xDFFF));
    EXPECT_EQ(replacement, Ren::Unicode::toUtf8(0x110000));
    EXPECT_EQ(replacement, Ren::Unicode::toUtf8(0xFFFFFFFF));
}

TEST(RenUtf8Tests, EverythingEncodable_DecodesBackToItself)
{
    for (char32_t codepoint = 0; codepoint <= 0x10FFFF; ++codepoint)
    {
        if (!Ren::Unicode::isCodepoint(codepoint))
            continue;

        const std::string encoded = Ren::Unicode::toUtf8(codepoint);

        std::size_t pos{0};
        ASSERT_EQ(codepoint, Ren::Unicode::nextCodepoint(encoded, pos))
            << static_cast<unsigned>(codepoint);
        ASSERT_EQ(encoded.size(), pos) << static_cast<unsigned>(codepoint);

        // And the same read the other way, which is the walk the right-justified draw
        // makes.
        ASSERT_EQ(codepoint, Ren::Unicode::previousCodepoint(encoded, pos))
            << static_cast<unsigned>(codepoint);
        ASSERT_EQ(0u, pos) << static_cast<unsigned>(codepoint);
    }
}
