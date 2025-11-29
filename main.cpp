#include "VTKWindow.hpp"

#include <QtSvg/QSvgRenderer>

#include "OSPRaytracer.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QSvgRenderer dummy(QString(":/assets/icons/ruler-line.svg"));
    VTKWindow window;

    // Command-line argument
    QStringList args = app.arguments();
    if (args.size() > 1) {
        QString path = args[1];
        window.loadData(path);
    }

    window.show();
    return app.exec();
}
