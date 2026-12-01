#include "TestSupport.h"

#include "core/Document.h"

#include <QDir>
#include <QStringList>
#include <gtest/gtest.h>

#include <cctype>
#include <string>
#include <utility>
#include <vector>

namespace {

std::vector<std::string> exampleFiles()
{
    std::vector<std::string> files;
    for (auto &name : QDir(KEYSCORE_MNX_EXAMPLES_DIR).entryList({"*.json"}, QDir::Files, QDir::Name)) {
        files.push_back(name.toStdString());
    }
    return files;
}

class MNXExamplesTest : public testing::TestWithParam<std::string> {};

}

TEST_P(MNXExamplesTest, LoadsAndRenders)
{
    auto path = std::string(KEYSCORE_MNX_EXAMPLES_DIR) + "/" + GetParam();
    auto document = Document::fromFile(path, test::resourcePath("mnx-schema.json"));
    ASSERT_TRUE(document) << document.error();

    auto controller = test::makeController(std::move(document.value()), {1200, 300});
    auto image = test::render(*controller);
    EXPECT_FALSE(image.isNull());
}

// Saving and reading back gives the same document, which draws the same and is saved the same.
TEST_P(MNXExamplesTest, SavesAndReadsBack)
{
    auto path = std::string(KEYSCORE_MNX_EXAMPLES_DIR) + "/" + GetParam();
    auto document = Document::fromFile(path, test::resourcePath("mnx-schema.json"));
    ASSERT_TRUE(document) << document.error();

    auto reloaded = test::reloaded(*document);
    ASSERT_TRUE(reloaded) << reloaded.error();
    EXPECT_EQ(test::describe(*reloaded), test::describe(*document));
    EXPECT_EQ(test::mnx(*reloaded), test::mnx(*document));

    auto controller = test::makeController(std::move(document.value()), {1200, 300});
    auto reloadedController = test::makeController(std::move(reloaded.value()), {1200, 300});
    EXPECT_EQ(test::svg(*reloadedController), test::svg(*controller));
}

INSTANTIATE_TEST_SUITE_P(W3C, MNXExamplesTest, testing::ValuesIn(exampleFiles()),
                         [](const testing::TestParamInfo<std::string> &info) {
                             auto name = info.param.substr(0, info.param.size() - 5);
                             for (auto &c : name) {
                                 if (!std::isalnum(static_cast<unsigned char>(c))) {
                                     c = '_';
                                 }
                             }
                             return name;
                         });
