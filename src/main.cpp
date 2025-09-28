#include "mainwindow.h"

#include <QApplication>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
	bool debugMode = false;
    if (argc > 1 && QString(argv[1]) == "-dbg") {
		debugMode = true;
	}
	MainWindow w(debugMode);
	w.show();
    return app.exec();
}
