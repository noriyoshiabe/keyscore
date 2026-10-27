#pragma once

#include "core/Controller.h"
#include "core/Document.h"
#include "core/MusicFont.h"

#include <QImage>
#include <QString>
#include <gtest/gtest.h>

#include <memory>
#include <string>

namespace test {

// Directory of the runtime resources copied next to the test executable.
std::string resourcePath(const std::string &name);

std::shared_ptr<const MusicFont> font();

std::shared_ptr<Controller> makeController(Document document, Size windowSize);

QImage render(Controller &controller);

// Compares the image with tests/snapshots/<name>.png.
// With KEYSCORE_UPDATE_SNAPSHOTS=1 the snapshot is (re)written instead.
// On mismatch the actual image is written to snapshot-output/ next to the test executable.
::testing::AssertionResult matchesSnapshot(const QImage &image, const QString &name);

}
