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

TEST(RenFontManifestTests, Palette_IsAbsentWhenTheArtIsAlreadyInColour)
{
    EXPECT_FALSE(parsed(c_Minimal).palette.has_value());
}

TEST(RenFontManifestTests, Palette_RunsFromOneInkToAnother)
{
    const Ren::FontManifest manifest = parsed(R"({
        "name": "white",
        "palette": { "from": "#FFFFFF", "to": "#FFFFB5" },
        "atlases": [ { "map": [ { "range": ["U+0041", "U+0042"] } ] } ]
    })");

    ASSERT_TRUE(manifest.palette.has_value());
    EXPECT_EQ((Ren::FontInk{ 0xFF, 0xFF, 0xFF }), manifest.palette->at(0.0));
    EXPECT_EQ((Ren::FontInk{ 0xFF, 0xFF, 0xB5 }), manifest.palette->at(1.0));
    EXPECT_EQ((Ren::FontInk{ 0xFF, 0xFF, 0xDA }), manifest.palette->at(0.5));
    EXPECT_FALSE(manifest.palette->accent.has_value());
}

TEST(RenFontManifestTests, Palette_NamingOneEndMeansAFlatColour)
{
    // Which is what the shadow fonts are: black all the way down.
    const Ren::FontManifest manifest = parsed(R"({
        "name": "shadow",
        "palette": { "from": "#000000" },
        "atlases": [ { "map": [ { "range": ["U+0041", "U+0042"] } ] } ]
    })");

    EXPECT_EQ((Ren::FontInk{ 0, 0, 0 }), manifest.palette->at(0.0));
    EXPECT_EQ((Ren::FontInk{ 0, 0, 0 }), manifest.palette->at(1.0));
}

TEST(RenFontManifestTests, Palette_CarriesAnAccentThatDoesNotRun)
{
    const Ren::FontManifest manifest = parsed(R"({
        "name": "green",
        "palette": { "from": "#00FF00", "to": "#036A00", "accent": "#48FF44" },
        "atlases": [ { "map": [ { "range": ["U+0041", "U+0042"] } ] } ]
    })");

    ASSERT_TRUE(manifest.palette->accent.has_value());
    EXPECT_EQ((Ren::FontInk{ 0x48, 0xFF, 0x44 }), *manifest.palette->accent);
}

TEST(RenFontManifestTests, Palette_OverridesInkSomeCharactersDifferently)
{
    // The prompt font's digits are one flat colour where its letters run the gradient.
    const Ren::FontManifest manifest = parsed(R"({
        "name": "prompt",
        "palette": {
            "from": "#FFFFFF", "to": "#FFFFB5",
            "overrides": [ { "range": ["U+0030", "U+0039"], "from": "#FFFF00" } ]
        },
        "atlases": [ { "map": [ { "range": ["U+0030", "U+0041"] } ] } ]
    })");

    EXPECT_EQ(10u, manifest.paletteOverrides.size());
    for (char32_t digit = U'0'; digit <= U'9'; ++digit)
    {
        ASSERT_TRUE(manifest.paletteOverrides.count(digit)) << static_cast<unsigned>(digit);
        EXPECT_EQ((Ren::FontInk{ 0xFF, 0xFF, 0x00 }), manifest.paletteOverrides.at(digit).at(0.0));
        EXPECT_EQ((Ren::FontInk{ 0xFF, 0xFF, 0x00 }), manifest.paletteOverrides.at(digit).at(1.0));
    }

    EXPECT_FALSE(manifest.paletteOverrides.count(U'A'));
}

TEST(RenFontManifestTests, PaletteStops_FollowInkThatDoesNotChangeEvenly)
{
    // The green font drops fast between its first two rows and then runs almost straight,
    // which two ends cannot describe: they land 25 out on the second row.
    const Ren::FontManifest manifest = parsed(R"({
        "name": "green",
        "palette": { "stops": [
            [0.0, "#00FF00"], [0.2, "#06CB00"], [1.0, "#036A00"] ] },
        "atlases": [ { "map": [ { "range": ["U+0041", "U+0042"] } ] } ]
    })");

    const Ren::FontPalette& palette = *manifest.palette;
    EXPECT_EQ((Ren::FontInk{ 0x00, 0xFF, 0x00 }), palette.at(0.0));
    EXPECT_EQ((Ren::FontInk{ 0x06, 0xCB, 0x00 }), palette.at(0.2));
    EXPECT_EQ((Ren::FontInk{ 0x03, 0x6A, 0x00 }), palette.at(1.0));

    // Between two stops the ink is mixed between those two, not between the ends.
    EXPECT_EQ((Ren::FontInk{ 0x03, 0xE5, 0x00 }), palette.at(0.1));
}

TEST(RenFontManifestTests, PaletteStops_ReadOutsideTheirRangeGiveTheNearest)
{
    const Ren::FontManifest manifest = parsed(R"({
        "name": "t",
        "palette": { "stops": [ [0.25, "#112233"], [0.75, "#445566"] ] },
        "atlases": [ { "map": [ { "list": ["U+0041"] } ] } ]
    })");

    EXPECT_EQ((Ren::FontInk{ 0x11, 0x22, 0x33 }), manifest.palette->at(0.0));
    EXPECT_EQ((Ren::FontInk{ 0x44, 0x55, 0x66 }), manifest.palette->at(1.0));
}

TEST(RenFontManifestTests, MalformedStops_AreRejected)
{
    const auto withPalette = [](const char* palette) {
        return std::string(R"({"name":"t","palette":)") + palette
            + R"(,"atlases":[{"map":[{"list":["U+0041"]}]}]})";
    };

    EXPECT_EQ(
        "stops are at least two inks, each at a place down the character",
        rejected(withPalette(R"({"stops":[[0.0,"#000000"]]})")));
    EXPECT_EQ(
        "a stop is a place down the character and an ink",
        rejected(withPalette(R"({"stops":[[0.0],[1.0,"#000000"]]})")));

    // Out of order, and outside the run.
    EXPECT_EQ(
        "stops run from 0 to 1 down the character, in order",
        rejected(withPalette(R"({"stops":[[1.0,"#000000"],[0.5,"#FFFFFF"]]})")));
    EXPECT_EQ(
        "stops run from 0 to 1 down the character, in order",
        rejected(withPalette(R"({"stops":[[0.0,"#000000"],[1.5,"#FFFFFF"]]})")));
}

TEST(RenFontManifestTests, MalformedPalette_IsRejected)
{
    const auto withPalette = [](const char* palette) {
        return std::string(R"({"name":"t","palette":)") + palette
            + R"(,"atlases":[{"map":[{"list":["U+0041"]}]}]})";
    };

    EXPECT_EQ(
        "a palette runs from one ink to another, each written #RRGGBB",
        rejected(withPalette(R"({"from":"red"})")));
    EXPECT_EQ(
        "a palette runs from one ink to another, each written #RRGGBB",
        rejected(withPalette(R"({"from":"#FFF"})")));
    EXPECT_EQ(
        "a palette runs from one ink to another, each written #RRGGBB",
        rejected(withPalette(R"({})")));
    EXPECT_EQ(
        "an accent is one ink, written #RRGGBB",
        rejected(withPalette(R"({"from":"#000000","accent":"#GGGGGG"})")));
    EXPECT_EQ(
        "an override names the range of characters it inks",
        rejected(withPalette(R"({"from":"#000000","overrides":[{"from":"#FFFFFF"}]})")));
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

TEST(RenFontManifestTests, AtlasFragment_DoesNotNeedAFontName)
{
    std::string error;
    const std::optional<Ren::FontManifest> fragment = Ren::parseFontManifestFragment(R"({
        "atlases": [{ "file": "script.png", "map": [{ "list": ["U+0410"] }] }]
    })", &error);

    ASSERT_TRUE(fragment.has_value()) << error;
    ASSERT_EQ(fragment->atlases.size(), 1u);
    EXPECT_EQ(fragment->glyphs.at(U'А').atlas, 0u);
    EXPECT_EQ(fragment->glyphs.at(U'А').cell, 0u);
}

TEST(RenFontManifestTests, AtlasFragment_RejectsFontWidePalette)
{
    std::string error;
    EXPECT_FALSE(Ren::parseFontManifestFragment(R"({
        "palette": { "from": "#FFFFFF" },
        "atlases": [{ "file": "script.png", "map": [{ "list": ["U+0410"] }] }]
    })", &error).has_value());
    EXPECT_EQ("an atlas fragment only describes atlases", error);
}

TEST(RenFontManifestTests, AtlasPath_TakesTheScaleFromTheFontAskedFor)
{
    // The font names the scale; every image it draws from is at that same scale.
    EXPECT_EQ(
        "gui/fonts/ascii.png",
        Ren::fontAtlasPath("gui/fonts/menu.png", "ascii.png"));
    for (const char* scale : { "2x", "3x", "4x", })
    {
        EXPECT_EQ(
            std::string("gui/fonts/ascii_") + scale + ".png",
            Ren::fontAtlasPath(std::string("gui/fonts/menu_") + scale + ".png", "ascii.png"))
            << scale;
    }

    // The atlas keeps its own extension, which need not be the font's.
    EXPECT_EQ(
        "gui/fonts/icons_2x.png",
        Ren::fontAtlasPath("gui/fonts/menu_2x.bmp", "icons.png"));

    // A font whose name merely ends in something suffix-shaped is at no scale at all.
    EXPECT_EQ("gui/fonts/ascii.png", Ren::fontAtlasPath("gui/fonts/max.png", "ascii.png"));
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
    for (const char* scaled : { "smallfnt_2x.png", "smallfnt_3x.png", "smallfnt_4x.bmp", })
    {
        EXPECT_EQ("gui/menu/smallfnt.json",
                  Ren::fontManifestPath(std::string("gui/menu/") + scaled))
            << scaled;
    }

    // A name that merely ends in something suffix-shaped keeps it.
    EXPECT_EQ("gui/menu/max.json", Ren::fontManifestPath("gui/menu/max.png"));
    EXPECT_EQ("gui/menu/a_0x.json", Ren::fontManifestPath("gui/menu/a_0x.png"));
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
