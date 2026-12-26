#pragma once

#include "core/Controller.h"
#include "core/Document.h"
#include "core/MusicFont.h"
#include "core/Tuning.h"
#include "core/Type.h"

#include <QImage>
#include <QString>
#include <gtest/gtest.h>

#include <expected>
#include <filesystem>
#include <memory>
#include <string>

namespace test {

// Directory of the runtime resources copied next to the test executable.
std::string resourcePath(const std::string &name);

std::shared_ptr<const MusicFont> font();

std::shared_ptr<Controller> makeController(Document document, Size windowSize);

// A part with the tuning of `preset` and one staff with `notation`, after the parts of `document`.
std::shared_ptr<Staff> addTabPart(Document &document, const TuningPreset &preset, StaffNotation notation);

QImage render(Controller &controller);

// The drawing as SVG text, laid out first as by render.
std::string svg(Controller &controller);

// The MNX that `document` is saved as.
std::string mnx(const Document &document);

// The content of `document` as text, without IDs, to compare two documents.
// A slur is written by the times of its events.
std::string describe(const Document &document);

// Validates the MNX file at `path` against the MNX schema, as every file that Keyscore saves must pass.
std::expected<void, std::string> validateMNX(const std::filesystem::path &path);

// Reads a document, for the tests that do not look at its warnings.
std::expected<Document, std::string> load(const std::filesystem::path &path);

// Saves `document` to a temporary MNX file, validates it, and reads it back.
// What Keyscore saves reads back without warnings.
std::expected<Document, std::string> reloaded(const Document &document);

// Compares the drawing with tests/snapshots/<name>.svg, up to the rounding of the numbers.
// With KEYSCORE_UPDATE_SNAPSHOTS=1 the snapshot is (re)written instead, unless it matches.
// The drawing is always written to snapshot-output/<name>.png next to the test executable, to check it by eye.
// On mismatch the actual SVG is written next to it.
::testing::AssertionResult matchesSnapshot(Controller &controller, const QString &name);

}
