#include "controllers/AppController.h"
#include "controllers/DocumentController.h"

#include <QFileInfo>
#include <QGuiApplication>
#include <QIcon>
#include <QPalette>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>
#include <QUrl>

namespace {

QPalette darkPalette()
{
    QPalette p;
    const QColor window(0x2a, 0x2a, 0x2a);
    const QColor base(0x1f, 0x1f, 0x1f);
    const QColor text(0xe6, 0xe6, 0xe6);
    const QColor disabled(0x7a, 0x7a, 0x7a);
    const QColor highlight(0x2f, 0x7c, 0xf6);

    p.setColor(QPalette::Window, window);
    p.setColor(QPalette::WindowText, text);
    p.setColor(QPalette::Base, base);
    p.setColor(QPalette::AlternateBase, window);
    p.setColor(QPalette::ToolTipBase, QColor(0x3a, 0x3a, 0x3a));
    p.setColor(QPalette::ToolTipText, text);
    p.setColor(QPalette::PlaceholderText, disabled);
    p.setColor(QPalette::Text, text);
    p.setColor(QPalette::Button, QColor(0x3c, 0x3c, 0x3e));
    p.setColor(QPalette::ButtonText, text);
    p.setColor(QPalette::BrightText, Qt::white);
    p.setColor(QPalette::Light, QColor(0x50, 0x50, 0x50));
    p.setColor(QPalette::Midlight, QColor(0x44, 0x44, 0x44));
    p.setColor(QPalette::Mid, QColor(0x30, 0x30, 0x30));
    p.setColor(QPalette::Dark, QColor(0x18, 0x18, 0x18));
    p.setColor(QPalette::Shadow, Qt::black);
    p.setColor(QPalette::Highlight, highlight);
    p.setColor(QPalette::HighlightedText, Qt::white);
    p.setColor(QPalette::Link, highlight);
    for (auto role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText})
        p.setColor(QPalette::Disabled, role, disabled);
    return p;
}

} // namespace

int main(int argc, char *argv[])
{
    QGuiApplication::setApplicationName(QStringLiteral("ThomisGaragenBand"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("Thomis GaragenBand"));
    QGuiApplication::setOrganizationName(QStringLiteral("ThomisGaragenBand"));
    QGuiApplication::setApplicationVersion(QStringLiteral(GB_VERSION));

    QGuiApplication app(argc, argv);
#ifndef Q_OS_MACOS
    // Window / taskbar icon at runtime (Windows also embeds it in the .exe, see platform/).
    // Not on macOS: the Dock uses the bundle's AppIcon.icns, and setting a window icon there
    // crashes in Qt 6.11 (QImage::toCGImage) for some PNG colour profiles.
    QGuiApplication::setWindowIcon(QIcon(QStringLiteral(":/qt/qml/ThomisGaragenBand/icons/appicon.png")));
#endif
    QQuickStyle::setStyle(QStringLiteral("Fusion"));
    QGuiApplication::setPalette(darkPalette());

    gb::AppController controller;

    // Command line: [song.gbproj] [--screenshot <file.png>] (the latter is a developer aid
    // that renders the main window into an image and quits).
    const QStringList args = QGuiApplication::arguments();
    QString screenshotPath;
    for (int i = 1; i < args.size(); ++i) {
        if (args.at(i) == QLatin1String("--screenshot") && i + 1 < args.size())
            screenshotPath = args.at(++i);
        else if (QFileInfo(args.at(i)).suffix() == QLatin1String("gbproj"))
            controller.document()->open(QUrl::fromLocalFile(args.at(i)));
    }

    QQmlApplicationEngine engine;
    engine.setInitialProperties({{QStringLiteral("app"), QVariant::fromValue(&controller)}});
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app, [] { QCoreApplication::exit(EXIT_FAILURE); },
        Qt::QueuedConnection);
    engine.loadFromModule("ThomisGaragenBand", "Main");

    if (!screenshotPath.isEmpty()) {
        QTimer::singleShot(2500, &app, [&engine, screenshotPath] {
            const auto roots = engine.rootObjects();
            if (auto *window = roots.isEmpty() ? nullptr : qobject_cast<QQuickWindow *>(roots.first()))
                window->grabWindow().save(screenshotPath);
            QCoreApplication::quit();
        });
    }

    return QGuiApplication::exec();
}
