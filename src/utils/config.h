#pragma once
#include <string>
#include <vector>
#include <QJsonObject>

struct AppConfig {
    std::string tdxDataPath = "F:/new_tdx";
    int trainingDays = 60;
    std::vector<int> selectedMAPeriods = {5, 10, 20, 60, 250};
    bool excludeST = true;
    bool excludeDelisted = true;
    bool excludeBJ = true;
    bool excludeFunds = true;
    double commissionRate = 0.00025;
    double stampTaxRate = 0.001;
    std::string defaultPeriod = "daily";

    static AppConfig load(const std::string& path);
    void save(const std::string& path) const;
};
