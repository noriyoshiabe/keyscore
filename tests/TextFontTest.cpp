#include "core/TextFont.h"
#include "TestSupport.h"

#include <gtest/gtest.h>

TEST(TextFontTest, WidthIsTheSumOfTheAdvanceWidths)
{
    auto &font = *test::textFont();
    EXPECT_FLOAT_EQ(font.width(""), 0);
    EXPECT_GT(font.width("W"), font.width("i"));
    EXPECT_FLOAT_EQ(font.width("Gt."), font.width("G") + font.width("t") + font.width("."));
    EXPECT_GT(font.capHeight(), 0.6f);
    EXPECT_LT(font.capHeight(), 0.8f);
}

TEST(TextFontTest, ReadsUTF8)
{
    auto &font = *test::textFont();
    EXPECT_EQ(font.glyphsFor("Flöte").size(), 5u);
    EXPECT_NE(font.glyphsFor("ö").front(), font.glyphsFor("o").front());
}

TEST(TextFontTest, CharactersThatTheFontDoesNotHaveGetOneGlyphEach)
{
    auto &font = *test::textFont();
    auto glyphs = font.glyphsFor("ギター");
    ASSERT_EQ(glyphs.size(), 3u);
    EXPECT_EQ(glyphs[0], glyphs[1]);
    EXPECT_GT(glyphs[0]->advanceWidth, 0);

    // A byte that is not UTF-8, and a character that is cut off.
    EXPECT_EQ(font.glyphsFor("\xFF"
                             "a")
                  .size(),
              2u);
    EXPECT_EQ(font.glyphsFor("\xE3\x82").size(), 1u);
}
