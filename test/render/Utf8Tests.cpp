#include <gtest/gtest.h>

#include "render/Utf8.hpp"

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
