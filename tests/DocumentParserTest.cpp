#include "TestSupport.h"

#include "core/Document.h"
#include "core/Type.h"

#include <gtest/gtest.h>

#include <string>

TEST(DocumentParserTest, ReadsKeySignatures)
{
    auto path = std::string(KEYSCORE_MNX_EXAMPLES_DIR) + "/key-signatures.json";
    auto document = Document::fromFile(path, test::resourcePath("mnx-schema.json"));
    ASSERT_TRUE(document) << document.error();

    auto &keySignatures = document->keySignatures;
    ASSERT_EQ(keySignatures.size(), 2u);
    EXPECT_EQ(keySignatures.at(Fraction(0, 1))->fifths, 4);
    EXPECT_EQ(keySignatures.at(Fraction(2, 1))->fifths, -4);
}
