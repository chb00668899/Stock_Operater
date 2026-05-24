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
    engine.rootContext()->setContextProperty("config", &controller);

    qmlRegisterType<KLinePainter>("StockTrainer", 1, 0, "KLinePainter");
    engine.rootContext()->setContextProperty("klinePainter", controller.painter());

    // Load QML from local filesystem (more reliable for development)
    const QUrl url = QUrl::fromLocalFile(
        QCoreApplication::applicationDirPath() + "/qml/main.qml");

    QObject::connect(&engine, &QQmlApplicationEngine::objectCreated,
        &app, [url](QObject *obj, const QUrl &objUrl) {
            if (!obj && url == objUrl) {
                qCritical() << "Failed to load QML:" << url;
                QCoreApplication::exit(-1);
            }
        }, Qt::QueuedConnection);

    QObject::connect(&engine, &QQmlApplicationEngine::warnings,
        &app, [](const QList<QQmlError>& warnings) {
            for (const auto& w : warnings)
                qWarning() << "QML Warning:" << w.toString();
        });

    engine.load(url);

    if (engine.rootObjects().isEmpty()) {
        qCritical() << "No root objects created - QML load failed";
        return -1;
    }

    return app.exec();
}
