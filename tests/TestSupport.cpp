#include "TestSupport.h"

#include "PainterContext.h"
#include "SvgContext.h"
#include "core/Controller.h"
#include "core/Document.h"
#include "core/DocumentWriter.h"
#include "core/MusicFont.h"
#include "core/ParseWarning.h"
#include "core/Tuning.h"
#include "core/TextFont.h"
#include "core/Type.h"
#include "core/Util.h"

#include <QByteArray>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QList>
#include <QPainter>
#include <QRegularExpression>
#include <QString>
#include <QTemporaryDir>
#include <gtest/gtest.h>
#include <nlohmann/json-schema.hpp>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cstdlib>
#include <exception>
#include <expected>
#include <filesystem>
#include <format>
#include <fstream>
#include <iterator>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

// Writes the bytes as they are, because a text mode would turn the line ends into CRLF on Windows.
bool writeFile(const QString &path, const QByteArray &content)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(content) == content.size();
}

// Whether the lines differ at most by one in the last decimal of their numbers, as rounding differs between platforms.
// See docs/decisions/0069-rounding-in-snapshots.md.
bool matchesUpToRounding(const QByteArray &expectedLine, const QByteArray &actualLine)
{
    if (expectedLine == actualLine) {
        return true;
    }

    static const QRegularExpression Decimal(R"(-?\d+\.(\d+))");
    auto expected = QString::fromUtf8(expectedLine);
    auto actual = QString::fromUtf8(actualLine);
    if (QString(expected).replace(Decimal, "0.0") != QString(actual).replace(Decimal, "0.0")) {
        return false;
    }

    // Without the point, a number counts the units of its last decimal.
    auto units = [](const QRegularExpressionMatch &match) { return match.captured(0).remove('.').toLongLong(); };
    auto expectedNumbers = Decimal.globalMatch(expected);
    auto actualNumbers = Decimal.globalMatch(actual);
    while (expectedNumbers.hasNext()) {
        auto expectedNumber = expectedNumbers.next();
        auto actualNumber = actualNumbers.next();
        if (expectedNumber.capturedLength(1) != actualNumber.capturedLength(1) || std::abs(units(expectedNumber) - units(actualNumber)) > 1) {
            return false;
        }
    }
    return true;
}

std::optional<std::string> firstDifference(const QByteArray &expected, const QByteArray &actual)
{
    auto expectedLines = expected.split('\n');
    auto actualLines = actual.split('\n');
    auto [expectedLine, actualLine] = std::ranges::mismatch(expectedLines, actualLines, matchesUpToRounding);
    if (expectedLine == expectedLines.end() && actualLine == actualLines.end()) {
        return std::nullopt;
    }
    auto text = [](const QList<QByteArray> &lines, auto line) {
        return line == lines.end() ? std::string("(end of file)") : line->toStdString();
    };
    return std::format("first difference at line {}:\n  expected: {}\n  actual:   {}",
                       std::distance(expectedLines.begin(), expectedLine) + 1,
                       text(expectedLines, expectedLine), text(actualLines, actualLine));
}

}

namespace test {

std::string resourcePath(const std::string &name)
{
    return (QCoreApplication::applicationDirPath() + "/resources/").toStdString() + name;
}

std::shared_ptr<Staff> addTabPart(Document &document, const TuningPreset &preset, StaffNotation notation)
{
    auto part = std::make_shared<Part>();
    part->id = ID::generate();
    document.addPart(part);
    document.setTuning(part, preset.tuning);
    document.setOctaveTransposition(part, preset.octaveTransposition);

    auto staff = std::make_shared<Staff>();
    staff->id = ID::generate();
    document.addStaff(part, staff);
    document.setNotation(staff, notation);
    return staff;
}

std::shared_ptr<const MusicFont> font()
{
    static auto cached = [] {
        auto loaded = MusicFont::load(resourcePath("Bravura.otf"), resourcePath("Bravura.json"));
        if (!loaded) {
            throw std::runtime_error(loaded.error());
        }
        return std::make_shared<const MusicFont>(std::move(loaded.value()));
    }();
    return cached;
}

std::shared_ptr<const TextFont> textFont()
{
    static auto cached = [] {
        auto loaded = TextFont::load(resourcePath("Edwin-Roman.otf"));
        if (!loaded) {
            throw std::runtime_error(loaded.error());
        }
        return std::make_shared<const TextFont>(std::move(loaded.value()));
    }();
    return cached;
}

std::shared_ptr<Controller> makeController(Document document, Size windowSize)
{
    auto controller = Controller::create(std::make_shared<Document>(std::move(document)), font(), textFont());
    // A page as large as the window, at 10 pixels per staff space, with small margins, keeps the snapshots small.
    controller->window->pageFormat = {windowSize / 10, 2};
    controller->window->showsPaper = false;
    controller->window->setWindowSize(windowSize);
    controller->window->layout();
    return controller;
}

QImage render(Controller &controller)
{
    // In the app, MainCanvas re-runs the layout when the document notifies a change.
    // Tests have no such observer, so lay out right before rendering.
    controller.window->layout();

    auto size = controller.window->sizeInPixel;
    QImage image(static_cast<int>(size.width), static_cast<int>(size.height), QImage::Format_ARGB32);
    image.fill(Qt::white);

    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    PainterContext ctx(&painter);
    controller.window->draw(ctx);
    painter.end();

    return image;
}

std::string svg(Controller &controller)
{
    controller.window->layout();
    SvgContext context(controller.window->sizeInPixel);
    controller.window->draw(context);
    return context.svg();
}

std::string mnx(const Document &document)
{
    auto written = DocumentWriter::write(document);
    if (!written) {
        throw std::runtime_error(written.error());
    }
    return written->dump();
}

std::string describe(const Document &document)
{
    std::string text;
    auto out = std::back_inserter(text);
    std::format_to(out, "measures {}\n", document.measureCount());
    for (auto &[time, timeSignature] : document.timeTable.timeSignatures) {
        std::format_to(out, "time {} {}/{}\n", time, timeSignature->count, timeSignature->unit);
    }
    for (auto &[time, keySignature] : document.keySignatures) {
        std::format_to(out, "key {} {}\n", time, keySignature->fifths);
    }
    for (auto &[time, barline] : document.barlines) {
        std::format_to(out, "barline {} {}\n", time, barline->barline);
    }
    for (auto &part : document.parts) {
        std::format_to(out, "part \"{}\" \"{}\" {}", part->name, part->shortName, part->octaveTransposition);
        for (auto &pitch : part->tuning) {
            std::format_to(out, " {}{}{}", pitch.step, pitch.alter, pitch.octave);
        }
        std::format_to(out, "\n");
        for (auto &staff : part->staffs) {
            std::format_to(out, " staff {}\n", staff->notation);
            for (auto &[time, clef] : staff->clefEvents) {
                std::format_to(out, "  clef {} {} {}\n", time, clef->sign, clef->staffPosition);
            }
            for (auto &voice : staff->voices) {
                std::format_to(out, "  voice\n");
                auto timeOf = [&](ID id) -> std::string {
                    auto it = std::ranges::find_if(voice->events, [&](auto &entry) { return entry.second->id == id; });
                    return it == voice->events.end() ? "none" : std::format("{}", it->first);
                };
                for (auto &[time, event] : voice->events) {
                    std::format_to(out, "   event {} {}", time, event->duration);
                    for (auto &note : event->as<NoteEvent>().notes) {
                        std::format_to(out, " {}{}{}{}", note->pitch.step, note->pitch.alter, note->pitch.octave, note->tied ? "~" : "");
                        if (note->tab) {
                            std::format_to(out, "/{}:{}", note->tab->string, note->tab->fret);
                        }
                    }
                    std::format_to(out, "\n");
                }
                for (auto &[time, tuplet] : voice->tuplets) {
                    std::format_to(out, "   tuplet {} {} {}:{}\n", time, tuplet->duration, tuplet->actual, tuplet->normal);
                }
                std::vector<std::string> slurs;
                for (auto &slur : voice->slurs) {
                    slurs.push_back(std::format("   slur {} {}\n", timeOf(slur->start), timeOf(slur->end)));
                }
                std::ranges::sort(slurs);
                for (auto &slur : slurs) {
                    text += slur;
                }
            }
        }
    }
    return text;
}

namespace {

class SchemaErrors : public nlohmann::json_schema::basic_error_handler {
public:
    std::vector<std::string> errors;

    void error(const nlohmann::json::json_pointer &pointer, const nlohmann::json &, const std::string &message) override
    {
        errors.push_back(pointer.to_string() + ": " + message);
    }
};

}

std::expected<void, std::string> validateMNX(const std::filesystem::path &path)
{
    try {
        nlohmann::json_schema::json_validator validator;
        validator.set_root_schema(nlohmann::json::parse(std::ifstream(KEYSCORE_MNX_SCHEMA)));
        SchemaErrors errors;
        validator.validate(nlohmann::json::parse(std::ifstream(path)), errors);
        if (!errors.errors.empty()) {
            return std::unexpected("Not valid MNX: " + util::join(errors.errors, ", "));
        }
        return {};
    }
    catch (const std::exception &e) {
        return std::unexpected(std::string("Cannot validate MNX: ") + e.what());
    }
}

std::expected<Document, std::string> load(const std::filesystem::path &path)
{
    auto parsed = Document::fromFile(path);
    if (!parsed) {
        return std::unexpected(parsed.error());
    }
    return std::move(parsed->document);
}

std::expected<Document, std::string> reloaded(const Document &document)
{
    QTemporaryDir dir;
    if (!dir.isValid()) {
        return std::unexpected("Failed to make a temporary directory.");
    }
    auto path = dir.filePath("document.json").toStdString();
    if (auto saved = document.save(path); !saved) {
        return std::unexpected(saved.error());
    }
    if (auto valid = validateMNX(path); !valid) {
        return std::unexpected(valid.error());
    }
    auto parsed = Document::fromFile(path);
    if (!parsed) {
        return std::unexpected(parsed.error());
    }
    if (!parsed->warnings.empty()) {
        return std::unexpected("Read back with warnings: " + parseWarningMessage(parsed->warnings.front().kind));
    }
    return std::move(parsed->document);
}

::testing::AssertionResult matchesSnapshot(Controller &controller, const QString &name)
{
    auto outputDir = QCoreApplication::applicationDirPath() + "/snapshot-output";
    QDir().mkpath(outputDir);
    auto imagePath = outputDir + "/" + name + ".png";
    if (!render(controller).save(imagePath)) {
        return ::testing::AssertionFailure() << "failed to write " << imagePath.toStdString();
    }

    SvgContext context(controller.window->sizeInPixel);
    controller.window->draw(context);
    auto actual = QByteArray::fromStdString(context.svg());

    auto snapshotPath = QString(KEYSCORE_SNAPSHOT_DIR) + "/" + name + ".svg";

    QFile snapshot(snapshotPath);
    auto exists = snapshot.open(QIODevice::ReadOnly);
    auto difference = exists ? firstDifference(snapshot.readAll(), actual) : std::nullopt;
    snapshot.close();

    if (qEnvironmentVariableIntValue("KEYSCORE_UPDATE_SNAPSHOTS") == 1) {
        if ((!exists || difference) && !writeFile(snapshotPath, actual)) {
            return ::testing::AssertionFailure() << "failed to write " << snapshotPath.toStdString();
        }
        return ::testing::AssertionSuccess();
    }

    auto actualPath = outputDir + "/" + name + ".svg";

    if (!exists) {
        writeFile(actualPath, actual);
        return ::testing::AssertionFailure() << "snapshot not found: " << snapshotPath.toStdString()
                                             << " (run with KEYSCORE_UPDATE_SNAPSHOTS=1 to create it; actual: " << actualPath.toStdString() << ")";
    }

    if (difference) {
        writeFile(actualPath, actual);
        return ::testing::AssertionFailure() << "differs from " << snapshotPath.toStdString() << " (actual: " << actualPath.toStdString() << ", image: " << imagePath.toStdString() << ")\n"
                                             << *difference;
    }

    return ::testing::AssertionSuccess();
}

}
