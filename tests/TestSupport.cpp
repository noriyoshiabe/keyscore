#include "TestSupport.h"

#include "PainterContext.h"
#include "core/Controller.h"
#include "core/Document.h"
#include "core/MusicFont.h"
#include "core/Type.h"

#include <QCoreApplication>
#include <QDir>
#include <QImage>
#include <QPainter>
#include <QString>
#include <gtest/gtest.h>

#include <cstdlib>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

namespace test {

std::string resourcePath(const std::string &name)
{
    return (QCoreApplication::applicationDirPath() + "/resources/").toStdString() + name;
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

std::shared_ptr<Controller> makeController(Document document, Size windowSize)
{
    auto controller = Controller::create(std::make_shared<Document>(std::move(document)), font());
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

::testing::AssertionResult matchesSnapshot(const QImage &image, const QString &name)
{
    // Anti-aliasing can differ slightly between platforms and Qt versions,
    // so small per-channel differences on a small share of pixels are tolerated.
    constexpr int ChannelTolerance = 32;
    constexpr double MismatchRatioTolerance = 0.002;

    auto snapshotPath = QString(KEYSCORE_SNAPSHOT_DIR) + "/" + name + ".png";

    if (qEnvironmentVariableIntValue("KEYSCORE_UPDATE_SNAPSHOTS") == 1) {
        if (!image.save(snapshotPath)) {
            return ::testing::AssertionFailure() << "failed to write " << snapshotPath.toStdString();
        }
        return ::testing::AssertionSuccess();
    }

    auto writeActual = [&] {
        auto outputDir = QCoreApplication::applicationDirPath() + "/snapshot-output";
        QDir().mkpath(outputDir);
        auto actualPath = outputDir + "/" + name + ".png";
        image.save(actualPath);
        return actualPath.toStdString();
    };

    QImage expected(snapshotPath);
    if (expected.isNull()) {
        return ::testing::AssertionFailure() << "snapshot not found: " << snapshotPath.toStdString()
                                             << " (run with KEYSCORE_UPDATE_SNAPSHOTS=1 to create it; actual: " << writeActual() << ")";
    }

    auto actual = image.convertToFormat(QImage::Format_ARGB32);
    expected = expected.convertToFormat(QImage::Format_ARGB32);

    if (actual.size() != expected.size()) {
        return ::testing::AssertionFailure() << "size differs from " << snapshotPath.toStdString() << " (actual: " << writeActual() << ")";
    }

    long mismatched = 0;
    for (int y = 0; y < actual.height(); ++y) {
        auto *a = reinterpret_cast<const QRgb *>(actual.constScanLine(y));
        auto *e = reinterpret_cast<const QRgb *>(expected.constScanLine(y));
        for (int x = 0; x < actual.width(); ++x) {
            if (std::abs(qRed(a[x]) - qRed(e[x])) > ChannelTolerance || std::abs(qGreen(a[x]) - qGreen(e[x])) > ChannelTolerance || std::abs(qBlue(a[x]) - qBlue(e[x])) > ChannelTolerance || std::abs(qAlpha(a[x]) - qAlpha(e[x])) > ChannelTolerance) {
                ++mismatched;
            }
        }
    }

    auto ratio = static_cast<double>(mismatched) / (actual.width() * actual.height());
    if (ratio > MismatchRatioTolerance) {
        return ::testing::AssertionFailure() << mismatched << " pixels differ from " << snapshotPath.toStdString()
                                             << " (actual: " << writeActual() << ")";
    }

    return ::testing::AssertionSuccess();
}

}
