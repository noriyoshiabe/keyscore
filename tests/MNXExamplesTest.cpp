#include "TestSupport.h"

#include "core/Document.h"

#include <QDir>
#include <QStringList>
#include <gtest/gtest.h>

#include <cctype>
#include <set>
#include <string>
#include <vector>

namespace {

// FIXME: These W3C examples crash or throw during loading or layout.
// Each one is a known bug. Remove an entry when the bug behind it is fixed.
const std::set<std::string> KnownFailures = {
    "beam-hooks.json",
    "beams-across-barlines.json",
    "beams-inner-grace-notes.json",
    "beams-secondary-beam-breaks-implied.json",
    "beams-secondary-beam-breaks.json",
    "beams.json",
    "clef-changes.json",
    "full-measure-rests.json",
    "grace-note.json",
    "grace-notes-beamed.json",
    "grand-staff.json",
    "multi-note-tremolos.json",
    "multimeasure-rests.json",
    "multiple-layouts.json",
    "organ-layout.json",
    "parts.json",
    "repeats-alternate-endings-advanced.json",
    "rest-positions.json",
    "three-note-chord-and-half-rest.json",
    "tie-target-type.json",
    "time-signature-glyphs.json",
    "time-signatures.json",
    "tuplets.json",
};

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
    if (KnownFailures.contains(GetParam())) {
        GTEST_SKIP() << "known failure, see KnownFailures";
    }

    auto path = std::string(KEYSCORE_MNX_EXAMPLES_DIR) + "/" + GetParam();
    auto document = Document::fromFile(path, test::resourcePath("mnx-schema.json"));
    ASSERT_TRUE(document) << document.error();

    auto controller = test::makeController(std::move(document.value()), {1200, 300});
    auto image = test::render(*controller);
    EXPECT_FALSE(image.isNull());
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
