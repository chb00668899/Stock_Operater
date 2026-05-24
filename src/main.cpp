#include <QApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QtQuickControls2/QQuickStyle>
#include <QFileInfo>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QDebug>
#include "app_controller.h"

static QFile g_logFile;

void log(const QString& msg) {
    if (!g_logFile.isOpen()) {
        g_logFile.setFileName(QCoreApplication::applicationDirPath() + "/startup.log");
        g_logFile.open(QIODevice::Append | QIODevice::Text);
    }
    QTextStream ts(&g_logFile);
    ts << QDateTime::currentDateTime().toString("hh:mm:ss.zzz")
       << " " << msg << "\n";
    ts.flush();
}

void qtMessageHandler(QtMsgType type, const QMessageLogContext& ctx, const QString& msg) {
    QString prefix;
    switch (type) {
        case QtDebugMsg:    prefix = "DEBUG"; break;
        case QtInfoMsg:     prefix = "INFO"; break;
        case QtWarningMsg:  prefix = "WARN"; break;
        case QtCriticalMsg: prefix = "CRIT"; break;
        case QtFatalMsg:    prefix = "FATAL"; break;
    }
    log(prefix + ": " + msg + " [" + (ctx.file ? ctx.file : "") + ":" + QString::number(ctx.line) + "]");
    if (type == QtFatalMsg) abort();
}

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QQuickStyle::setStyle("Fusion");
    qInstallMessageHandler(qtMessageHandler);
    log("=== app started ===");

    QString qmlPath = QCoreApplication::applicationDirPath() + "/qml/main.qml";
    log("qml path: " + qmlPath + " exists=" + (QFileInfo::exists(qmlPath) ? "true" : "false"));

    AppController controller;
    log("controller constructed, calling init...");
    if (!controller.initialize()) {
        log("FATAL: controller init failed");
        return -1;
    }
    log("controller init ok");

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("appController", &controller);
    engine.rootContext()->setContextProperty("tradePanel", &controller);
    engine.rootContext()->setContextProperty("accountManager", &controller);
    engine.rootContext()->setContextProperty("trainingSession", &controller);
    engine.rootContext()->setContextProperty("config", &controller);

    qmlRegisterType<KLinePainter>("StockTrainer", 1, 0, "KLinePainter");
    engine.rootContext()->setContextProperty("klinePainter", controller.painter());
    log("loading QML...");

    engine.load(QUrl::fromLocalFile(qmlPath));
    log("QML loaded, rootObjects=" + QString::number(engine.rootObjects().size()));

    if (engine.rootObjects().isEmpty()) {
        log("FATAL: no root objects - exiting");
        return -1;
    }

    log("entering event loop");
    return app.exec();
}
