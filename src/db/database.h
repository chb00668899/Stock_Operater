#pragma once
#include <QSqlDatabase>
#include <QSqlQuery>
#include <string>
#include "data/kline_bar.h"

class Database {
public:
    explicit Database(const std::string& dbPath);
    ~Database();
    bool open();
    void createTables();

    // Account CRUD
    std::string createAccount(const std::string& name,
                               const std::string& description = "");
    bool deleteAccount(const std::string& id);
    QSqlQuery listAccounts();

    // Trade records
    bool saveTradeRecord(const std::string& accountId,
                          const TradeRecord& record);
    QSqlQuery getTradeRecords(const std::string& accountId);

    // Training sessions
    bool saveTrainingSession(const std::string& accountId,
                              const std::string& stockCode,
                              int trainingDays, double returnRate);

private:
    std::string m_dbPath;
};
