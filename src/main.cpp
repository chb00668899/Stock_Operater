#include <QApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QtQuickControls2/QQuickStyle>
#include <QDebug>
#include "app_controller.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QQuickStyle::setStyle("Fusion");

    AppController controller;
    if (!controller.initialize()) {
        qCritical() << "AppController initialization failed";
        return -1;
    }

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("appController", &controller);
    engine.rootContext()->setContextProperty("tradePanel", &controller);
    engine.rootContext()->setContextProperty("accountManager", &controller);
    engine.rootContext()->setContextProperty("trainingSession", &controller);

    qmlRegisterType<KLinePainter>("StockTrainer", 1, 0, "KLinePainter");

    const QString qmlPath = QCoreApplication::applicationDirPath() + "/qml/main.qml";
    engine.load(QUrl::fromLocalFile(qmlPath));

    if (engine.rootObjects().isEmpty()) {
        qCritical() << "Failed to load QML:" << qmlPath;
        return -1;
    }

    return app.exec();
}
