#include "config.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>

AppConfig AppConfig::load(const std::string& path) {
    AppConfig cfg;
    QFile file(QString::fromStdString(path));
    if (!file.open(QIODevice::ReadOnly)) return cfg;

    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    QJsonObject obj = doc.object();

    if (obj.contains("tdx_data_path"))
        cfg.tdxDataPath = obj["tdx_data_path"].toString().toStdString();
    if (obj.contains("training_days"))
        cfg.trainingDays = obj["training_days"].toInt(60);
    if (obj.contains("selected_ma_periods")) {
        cfg.selectedMAPeriods.clear();
        for (auto&& v : obj["selected_ma_periods"].toArray())
            cfg.selectedMAPeriods.push_back(v.toInt());
    }
    if (obj.contains("exclude_st"))
        cfg.excludeST = obj["exclude_st"].toBool(true);
    if (obj.contains("exclude_bj"))
        cfg.excludeBJ = obj["exclude_bj"].toBool(true);
    if (obj.contains("exclude_funds"))
        cfg.excludeFunds = obj["exclude_funds"].toBool(true);
    if (obj.contains("commission_rate"))
        cfg.commissionRate = obj["commission_rate"].toDouble(0.00025);
    if (obj.contains("stamp_tax_rate"))
        cfg.stampTaxRate = obj["stamp_tax_rate"].toDouble(0.001);
    if (obj.contains("default_period"))
        cfg.defaultPeriod = obj["default_period"].toString().toStdString();

    return cfg;
}

void AppConfig::save(const std::string& path) const {
    QJsonObject obj;
    obj["tdx_data_path"] = QString::fromStdString(tdxDataPath);
    obj["training_days"] = trainingDays;
    QJsonArray maArr;
    for (int p : selectedMAPeriods) maArr.append(p);
    obj["selected_ma_periods"] = maArr;
    obj["exclude_st"] = excludeST;
    obj["exclude_bj"] = excludeBJ;
    obj["exclude_funds"] = excludeFunds;
    obj["commission_rate"] = commissionRate;
    obj["stamp_tax_rate"] = stampTaxRate;
    obj["default_period"] = QString::fromStdString(defaultPeriod);

    QFile file(QString::fromStdString(path));
    if (file.open(QIODevice::WriteOnly))
        file.write(QJsonDocument(obj).toJson());
}
