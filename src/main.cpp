#include <QApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QtQuickControls2/QQuickStyle>
#include <QMessageBox>
#include <QFileInfo>
#include <QDebug>
#include "app_controller.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QQuickStyle::setStyle("Fusion");

    // Debug: confirm process started
    QString qmlPath = QCoreApplication::applicationDirPath() + "/qml/main.qml";
    bool qmlExists = QFileInfo::exists(qmlPath);
    qDebug() << "QML path:" << qmlPath << "exists:" << qmlExists;

    if (!qmlExists) {
        QMessageBox::critical(nullptr, "Error",
            "QML file not found:\n" + qmlPath);
        return -1;
    }

    AppController controller;
    if (!controller.initialize()) {
        QMessageBox::critical(nullptr, "Error",
            "AppController initialization failed.\nCheck TDX data path in config.json");
        return -1;
    }

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("appController", &controller);
    engine.rootContext()->setContextProperty("tradePanel", &controller);
    engine.rootContext()->setContextProperty("accountManager", &controller);
    engine.rootContext()->setContextProperty("trainingSession", &controller);
    engine.rootContext()->setContextProperty("config", &controller);

    qmlRegisterType<KLinePainter>("StockTrainer", 1, 0, "KLinePainter");
    engine.rootContext()->setContextProperty("klinePainter", controller.painter());

    const QUrl url = QUrl::fromLocalFile(qmlPath);
    engine.load(url);

    if (engine.rootObjects().isEmpty()) {
        QMessageBox::critical(nullptr, "QML Load Error",
            "Failed to load QML.\nPath: " + qmlPath);
        return -1;
    }

    return app.exec();
}
