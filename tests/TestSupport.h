#pragma once

#include "core/Controller.h"
#include "core/Document.h"
#include "core/MusicFont.h"
#include "core/Type.h"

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

// Compares the drawing with tests/snapshots/<name>.svg.
// With KEYSCORE_UPDATE_SNAPSHOTS=1 the snapshot is (re)written instead.
// The drawing is always written to snapshot-output/<name>.png next to the test executable, to check it by eye.
// On mismatch the actual SVG is written next to it.
::testing::AssertionResult matchesSnapshot(Controller &controller, const QString &name);

}
