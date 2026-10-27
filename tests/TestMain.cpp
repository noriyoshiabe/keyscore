#include <QGuiApplication>
#include <gtest/gtest.h>

int main(int argc, char **argv)
{
    // Rendering into a QImage needs no window system.
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QGuiApplication app(argc, argv);

    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
