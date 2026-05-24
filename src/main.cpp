#include <QApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QtQuickControls2/QQuickStyle>
#include <QMessageBox>
#include <QFileInfo>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include "app_controller.h"

void log(const QString& msg) {
    QFile f(QCoreApplication::applicationDirPath() + "/startup.log");
    f.open(QIODevice::Append | QIODevice::Text);
    QTextStream ts(&f);
    ts << QDateTime::currentDateTime().toString("hh:mm:ss.zzz")
       << " " << msg << "\n";
    ts.flush();
    f.flush();
    f.close();
}

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QQuickStyle::setStyle("Fusion");
    log("app started");

    QString qmlPath = QCoreApplication::applicationDirPath() + "/qml/main.qml";
    log("qml path: " + qmlPath + " exists=" + (QFileInfo::exists(qmlPath) ? "true" : "false"));

    log("step 3: creating AppController...");
    AppController controller;
    log("step 4: AppController constructed, calling init...");
    if (!controller.initialize()) {
        log("FATAL: controller init failed");
        return -1;
    }
    log("controller initialized ok");

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("appController", &controller);
    engine.rootContext()->setContextProperty("tradePanel", &controller);
    engine.rootContext()->setContextProperty("accountManager", &controller);
    engine.rootContext()->setContextProperty("trainingSession", &controller);
    engine.rootContext()->setContextProperty("config", &controller);

    qmlRegisterType<KLinePainter>("StockTrainer", 1, 0, "KLinePainter");
    engine.rootContext()->setContextProperty("klinePainter", controller.painter());
    log("qml context properties set, loading...");

    engine.load(QUrl::fromLocalFile(qmlPath));
    log("qml load returned, rootObjects count=" + QString::number(engine.rootObjects().size()));

    if (engine.rootObjects().isEmpty()) {
        log("FATAL: no root objects");
        return -1;
    }

    log("entering event loop");
    return app.exec();
}
