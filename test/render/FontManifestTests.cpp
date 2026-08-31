#include <gtest/gtest.h>

#include "render/FontManifest.hpp"

//////////////////////////////////////////////////////////////////////////////

namespace
{

Ren::FontManifest parsed(std::string_view text)
{
    std::string error;
    const std::optional<Ren::FontManifest> manifest = Ren::parseFontManifest(text, &error);
    EXPECT_TRUE(manifest.has_value()) << error;
    return manifest.value_or(Ren::FontManifest{});
}

std::string rejected(std::string_view text)
{
    std::string error;
    EXPECT_FALSE(Ren::parseFontManifest(text, &error).has_value());
    return error;
}

constexpr const char* c_Minimal = R"({
    "name": "test",
    "atlases": [ { "file": "test.png", "map": [ { "range": ["U+0041", "U+0043"] } ] } ]
})";

} // namespace

TEST(RenFontManifestTests, Range_PutsCharactersInCellOrder)
{
    const Ren::FontManifest manifest = parsed(c_Minimal);

    EXPECT_EQ("test", manifest.name);
    ASSERT_EQ(1u, manifest.atlases.size());
    EXPECT_EQ("test.png", manifest.atlases[0].file);
    EXPECT_EQ(3u, manifest.atlases[0].cellCount);

    ASSERT_EQ(3u, manifest.glyphs.size());
    EXPECT_EQ(0u, manifest.glyphs.at(U'A').cell);
    EXPECT_EQ(1u, manifest.glyphs.at(U'B').cell);
    EXPECT_EQ(2u, manifest.glyphs.at(U'C').cell);
}

TEST(RenFontManifestTests, Skip_PassesOverCellsWithoutClaimingThem)
{
    const Ren::FontManifest manifest = parsed(R"({
        "name": "test",
        "atlases": [ { "file": "t.png", "map": [ { "skip": 32 }, { "range": ["U+0020", "U+0021"] } ] } ]
    })");

    EXPECT_EQ(34u, manifest.atlases[0].cellCount);
    EXPECT_EQ(32u, manifest.glyphs.at(U' ').cell);
    EXPECT_EQ(33u, manifest.glyphs.at(U'!').cell);
}

TEST(RenFontManifestTests, List_TakesScatteredCharacters)
{
    // The punctuation the legacy strip keeps in one block, in cell order.
    const Ren::FontManifest manifest = parsed(R"({
        "name": "test",
        "atlases": [ { "file": "t.png", "map": [
            { "list": ["U+201A", "U+0192", "U+201E", "U+2026"] } ] } ]
    })");

    EXPECT_EQ(4u, manifest.atlases[0].cellCount);
    EXPECT_EQ(0u, manifest.glyphs.at(U'\u201a').cell);
    EXPECT_EQ(1u, manifest.glyphs.at(U'\u0192').cell);
    EXPECT_EQ(3u, manifest.glyphs.at(U'\u2026').cell);
}

TEST(RenFontManifestTests, ListNull_KeepsTheCellsAfterItAligned)
{
    // The code page leaves 0x81 blank, so nothing may claim that cell, but the characters
    // after it must still land where they are drawn.
    const Ren::FontManifest manifest = parsed(R"({
        "name": "test",
        "atlases": [ { "file": "t.png", "map": [
            { "list": ["U+20AC", null, "U+201A"] } ] } ]
    })");

    EXPECT_EQ(3u, manifest.atlases[0].cellCount);
    EXPECT_EQ(2u, manifest.glyphs.size());
    EXPECT_EQ(0u, manifest.glyphs.at(U'\u20ac').cell);
    EXPECT_EQ(2u, manifest.glyphs.at(U'\u201a').cell);
}

TEST(RenFontManifestTests, PrivateUse_IsJustAnotherCharacter)
{
    const Ren::FontManifest manifest = parsed(R"({
        "name": "test",
        "atlases": [ { "file": "t.png", "map": [ { "list": ["U+E040"] } ] } ]
    })");

    EXPECT_EQ(0u, manifest.glyphs.at(0xE040).cell);
}

TEST(RenFontManifestTests, SeveralAtlases_AreNumberedInOrder)
{
    const Ren::FontManifest manifest = parsed(R"({
        "name": "test",
        "atlases": [
            { "file": "text.png", "map": [ { "range": ["U+0041", "U+0042"] } ] },
            { "file": "icons.png", "map": [ { "list": ["U+E000", "U+E001"] } ] }
        ]
    })");

    ASSERT_EQ(2u, manifest.atlases.size());
    EXPECT_EQ(0u, manifest.glyphs.at(U'A').atlas);
    EXPECT_EQ(1u, manifest.glyphs.at(0xE001).atlas);
    EXPECT_EQ(1u, manifest.glyphs.at(0xE001).cell);
}

TEST(RenFontManifestTests, Metrics_AreReadWhenGivenAndZeroWhenNot)
{
    const Ren::FontManifest withMetrics = parsed(R"({
        "name": "test",
        "metrics": { "ascender": 6, "descender": 0, "capHeight": 5 },
        "atlases": [ { "file": "t.png", "map": [ { "range": ["U+0041", "U+0041"] } ] } ]
    })");
    EXPECT_EQ(6, withMetrics.metrics.ascender);
    EXPECT_EQ(5, withMetrics.metrics.capHeight);

    EXPECT_EQ(0, parsed(c_Minimal).metrics.ascender);
}

TEST(RenFontManifestTests, DuplicateCharacter_IsRejected)
{
    EXPECT_EQ("two cells claim the same character", rejected(R"({
        "name": "test",
        "atlases": [ { "file": "t.png", "map": [
            { "range": ["U+0041", "U+0043"] }, { "list": ["U+0042"] } ] } ]
    })"));
}

TEST(RenFontManifestTests, RangeCrossingSurrogates_IsRejected)
{
    EXPECT_EQ("a range cannot include surrogates", rejected(R"({
        "name": "test",
        "atlases": [ { "map": [ { "range": ["U+D7FF", "U+E000"] } ] } ]
    })"));
}

TEST(RenFontManifestTests, InvalidMetrics_AreRejected)
{
    for (const char* value : { "\"8\"", "8.5", "18446744073709551615", "-9223372036854775808" })
    {
        const std::string manifest = std::string(R"({"name":"test","metrics":{"ascender":)") + value
            + R"(},"atlases":[{"map":[{"list":["U+0041"]}]}]})";
        EXPECT_EQ("font metrics must be integers in range", rejected(manifest)) << value;
    }
}

TEST(RenFontManifestTests, MalformedCodepoint_IsRejected)
{
    const std::string expected = "a character is written U+ followed by up to six hex digits";
    // U+D800 is a surrogate half, which names no character; U+110000 is past the end of
    // Unicode. Neither may reach a cell.
    for (const char* bad : { "\"65\"", "\"U+\"", "\"U+GGGG\"", "\"U+110000\"", "\"U+D800\"", "\"0x41\"", })
    {
        const std::string text = std::string(R"({"name":"t","atlases":[{"file":"f","map":[{"list":[)")
            + bad + R"(]}]}]})";
        EXPECT_EQ(expected, rejected(text)) << bad;
    }
}

TEST(RenFontManifestTests, BackwardsRange_IsRejected)
{
    EXPECT_EQ("a range ends before it begins", rejected(R"({
        "name": "test",
        "atlases": [ { "file": "t.png", "map": [ { "range": ["U+0043", "U+0041"] } ] } ]
    })"));
}

TEST(RenFontManifestTests, StructuralMistakes_AreRejected)
{
    EXPECT_EQ("the manifest is not a JSON object", rejected("not json at all"));
    EXPECT_EQ("the manifest is not a JSON object", rejected("[]"));
    EXPECT_EQ("the manifest has no name", rejected(R"({"atlases":[]})"));
    EXPECT_EQ("the manifest lists no atlases", rejected(R"({"name":"t"})"));
    EXPECT_EQ("the manifest lists no atlases", rejected(R"({"name":"t","atlases":[]})"));
    EXPECT_EQ(
        "an atlas names the file its art is in",
        rejected(R"({"name":"t","atlases":[{"file":7,"map":[]}]})"));
    EXPECT_EQ(
        "an atlas maps its cells onto characters",
        rejected(R"({"name":"t","atlases":[{"file":"f"}]})"));
    EXPECT_EQ(
        "a run is one of skip, range or list",
        rejected(R"({"name":"t","atlases":[{"file":"f","map":[{"nonsense":1}]}]})"));
}

TEST(RenFontManifestTests, Comments_AreAllowed)
{
    // A manifest is a table only a human reading it against the art can check, so it has
    // to be able to say which cell a row starts at.
    const Ren::FontManifest manifest = parsed(R"({
        "name": "test", // the font this describes
        "atlases": [ { "file": "t.png", "map": [
            /* cells 0 to 31 hold no character */
            { "skip": 32 },
            { "range": ["U+0041", "U+0042"] } // 0x20
        ] } ]
    })");

    EXPECT_EQ(34u, manifest.atlases[0].cellCount);
    EXPECT_EQ(32u, manifest.glyphs.at(U'A').cell);
}

TEST(RenFontManifestTests, AtlasWithoutAFile_MeansTheFontsOwnArt)
{
    // Which is what every font whose art is all in one image has always meant.
    const Ren::FontManifest manifest = parsed(R"({
        "name": "test",
        "atlases": [ { "map": [ { "range": ["U+0041", "U+0043"] } ] } ]
    })");

    ASSERT_EQ(1u, manifest.atlases.size());
    EXPECT_TRUE(manifest.atlases[0].file.empty());
    EXPECT_EQ(3u, manifest.atlases[0].cellCount);
    EXPECT_EQ(0u, manifest.glyphs.at(U'A').atlas);
}

TEST(RenFontManifestTests, AtlasPath_TakesTheScaleFromTheFontAskedFor)
{
    // The font names the scale; every image it draws from is at that same scale.
    EXPECT_EQ(
        "gui/fonts/ascii.png",
        Ren::fontAtlasPath("gui/fonts/menu.png", "ascii.png"));
    EXPECT_EQ(
        "gui/fonts/ascii_2x.png",
        Ren::fontAtlasPath("gui/fonts/menu_2x.png", "ascii.png"));

    // The atlas keeps its own extension, which need not be the font's.
    EXPECT_EQ(
        "gui/fonts/icons_2x.png",
        Ren::fontAtlasPath("gui/fonts/menu_2x.bmp", "icons.png"));
}

TEST(RenFontManifestTests, AtlasPath_SitsBesideTheFont)
{
    EXPECT_EQ("ascii.png", Ren::fontAtlasPath("menu.png", "ascii.png"));
    EXPECT_EQ(
        "c:/games/my.game/gui/ascii.png",
        Ren::fontAtlasPath("c:/games/my.game/gui/menu.bmp", "ascii.png"));
}

TEST(RenFontManifestTests, SeveralAtlases_EachNameTheirOwnArt)
{
    const Ren::FontManifest manifest = parsed(R"({
        "name": "test",
        "atlases": [
            { "file": "text.png", "map": [ { "range": ["U+0041", "U+0042"] } ] },
            { "file": "icons.png", "map": [ { "list": ["U+E000"] } ] }
        ]
    })");

    EXPECT_EQ("text.png", manifest.atlases[0].file);
    EXPECT_EQ("icons.png", manifest.atlases[1].file);
    EXPECT_EQ(1u, manifest.glyphs.at(0xE000).atlas);
}

TEST(RenFontManifestTests, ManifestPath_SitsBesideTheAtlas)
{
    EXPECT_EQ("gui/menu/smallfnt.json", Ren::fontManifestPath("gui/menu/smallfnt.bmp"));
    EXPECT_EQ("gui/menu/promtfnt.json", Ren::fontManifestPath("gui/menu/promtfnt.png"));
}

TEST(RenFontManifestTests, ManifestPath_IsSharedByEveryScale)
{
    // The character a cell carries does not change with the size the art was drawn at.
    EXPECT_EQ("gui/menu/smallfnt.json", Ren::fontManifestPath("gui/menu/smallfnt_2x.png"));
    EXPECT_EQ("gui/menu/smallfnt.json", Ren::fontManifestPath("gui/menu/smallfnt_2x.bmp"));
}

TEST(RenFontManifestTests, ManifestPath_LeavesADottedDirectoryAlone)
{
    EXPECT_EQ("c:/games/my.game/gui/smallfnt.json", Ren::fontManifestPath("c:/games/my.game/gui/smallfnt.bmp"));
    EXPECT_EQ("no_extension.json", Ren::fontManifestPath("no_extension"));
}

TEST(RenFontManifestTests, Failure_LeavesNoManifestBehind)
{
    std::string error;
    EXPECT_FALSE(Ren::parseFontManifest("{}", &error).has_value());
    EXPECT_FALSE(error.empty());

    // A caller that does not want the sentence may say so.
    EXPECT_FALSE(Ren::parseFontManifest("{}", nullptr).has_value());
}
