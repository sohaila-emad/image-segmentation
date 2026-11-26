#include <QApplication>
#include <QCommandLineParser>
#include <QSettings>

#include "MainWindow.h"
#include "Theme.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("SegmentationStudio");
    QApplication::setOrganizationName("BUC");
    QApplication::setStyle("Fusion");  // same look on every PC; our theme is painted on top

    QSettings settings;
    theme::apply(settings.value("theme", "Pink").toString());

    QCommandLineParser parser;
    parser.addPositionalArgument("image", "Optional image to open at start-up.");
    parser.process(app);

    MainWindow w;
    w.show();
    const QStringList args = parser.positionalArguments();
    if (!args.isEmpty()) w.loadImageFile(args.first());
    return app.exec();
}
