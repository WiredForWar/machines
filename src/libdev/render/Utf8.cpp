#include "render/Utf8.hpp"

namespace
{

bool isContinuation(unsigned char byte)
{
    return (byte & 0xC0) == 0x80;
}

} // namespace

namespace Ren::Unicode
{

char32_t nextCodepoint(std::string_view text, std::size_t& pos)
{
    const std::size_t size{text.size()};
    if (pos >= size)
        return ReplacementCharacter;

    const unsigned char lead{static_cast<unsigned char>(text[pos])};
    ++pos;

    if (lead < 0x80)
        return lead;

    std::size_t continuationBytes{};
    char32_t result{};
    char32_t smallestEncodable{};

    if (lead >= 0xC2 && lead <= 0xDF)
    {
        continuationBytes = 1;
        result = lead & 0x1F;
        smallestEncodable = 0x80;
    }
    else if (lead >= 0xE0 && lead <= 0xEF)
    {
        continuationBytes = 2;
        result = lead & 0x0F;
        smallestEncodable = 0x800;
    }
    else if (lead >= 0xF0 && lead <= 0xF4)
    {
        continuationBytes = 3;
        result = lead & 0x07;
        smallestEncodable = 0x10000;
    }
    else
    {
        // 0x80 to 0xBF is a continuation byte with no lead in front of it, 0xC0 and 0xC1
        // could only ever spell an overlong ASCII character, and 0xF5 upwards is past the
        // end of the encodable range.
        return ReplacementCharacter;
    }

    if (pos + continuationBytes > size)
        return ReplacementCharacter;

    for (std::size_t i = 0; i < continuationBytes; ++i)
    {
        const unsigned char byte{static_cast<unsigned char>(text[pos + i])};
        if (!isContinuation(byte))
            return ReplacementCharacter;

        result = (result << 6) | (byte & 0x3F);
    }

    // An overlong encoding spells a character that a shorter sequence already spells. It is
    // rejected along with everything that is no character, so that one character has
    // exactly one encoding.
    if (result < smallestEncodable || !isCodepoint(result))
        return ReplacementCharacter;

    pos += continuationBytes;
    return result;
}

} // namespace Ren::Unicode
