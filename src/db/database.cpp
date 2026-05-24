#include "database.h"
#include <QSqlError>
#include <QUuid>

Database::Database(const std::string& dbPath) : m_dbPath(dbPath) {}

Database::~Database() {
    if (QSqlDatabase::contains("main_conn"))
        QSqlDatabase::database("main_conn").close();
}

bool Database::open() {
    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE", "main_conn");
    db.setDatabaseName(QString::fromStdString(m_dbPath));
    if (!db.open()) return false;
    createTables();
    return true;
}

void Database::createTables() {
    QSqlQuery q(QSqlDatabase::database("main_conn"));
    q.exec(R"(
        CREATE TABLE IF NOT EXISTS accounts (
            id TEXT PRIMARY KEY,
            name TEXT NOT NULL,
            description TEXT DEFAULT '',
            initial_capital REAL NOT NULL DEFAULT 2000000.0,
            cash REAL NOT NULL DEFAULT 2000000.0,
            holdings INTEGER NOT NULL DEFAULT 0,
            cost_basis REAL NOT NULL DEFAULT 0.0,
            holding_buy_day INTEGER DEFAULT -1,
            created_at TEXT DEFAULT (datetime('now'))
        )
    )");
    q.exec(R"(
        CREATE TABLE IF NOT EXISTS trades (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            account_id TEXT NOT NULL,
            stock_code TEXT NOT NULL,
            direction TEXT NOT NULL,
            price REAL NOT NULL,
            volume INTEGER NOT NULL,
            commission REAL NOT NULL DEFAULT 0.0,
            stamp_tax REAL NOT NULL DEFAULT 0.0,
            period TEXT NOT NULL DEFAULT 'daily',
            trade_time TEXT DEFAULT (datetime('now')),
            FOREIGN KEY (account_id) REFERENCES accounts(id)
        )
    )");
    q.exec(R"(
        CREATE TABLE IF NOT EXISTS training_sessions (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            account_id TEXT NOT NULL,
            stock_code TEXT NOT NULL,
            training_days INTEGER NOT NULL,
            return_rate REAL NOT NULL,
            completed_at TEXT DEFAULT (datetime('now')),
            FOREIGN KEY (account_id) REFERENCES accounts(id)
        )
    )");
}

std::string Database::createAccount(const std::string& name,
                                     const std::string& description) {
    QString id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    QSqlQuery q(QSqlDatabase::database("main_conn"));
    q.prepare("INSERT INTO accounts (id, name, description) VALUES (?, ?, ?)");
    q.addBindValue(id);
    q.addBindValue(QString::fromStdString(name));
    q.addBindValue(QString::fromStdString(description));
    q.exec();
    return id.toStdString();
}

bool Database::deleteAccount(const std::string& id) {
    QSqlDatabase db = QSqlDatabase::database("main_conn");
    QSqlQuery q(db);
    q.prepare("DELETE FROM trades WHERE account_id = ?");
    q.addBindValue(QString::fromStdString(id));
    q.exec();
    q.prepare("DELETE FROM training_sessions WHERE account_id = ?");
    q.addBindValue(QString::fromStdString(id));
    q.exec();
    q.prepare("DELETE FROM accounts WHERE id = ?");
    q.addBindValue(QString::fromStdString(id));
    return q.exec();
}

QSqlQuery Database::listAccounts() {
    QSqlQuery q(QSqlDatabase::database("main_conn"));
    q.exec("SELECT * FROM accounts ORDER BY created_at DESC");
    return q;
}

bool Database::saveTradeRecord(const std::string& accountId,
                                const TradeRecord& record) {
    QSqlQuery q(QSqlDatabase::database("main_conn"));
    q.prepare(R"(
        INSERT INTO trades (account_id, stock_code, direction, price,
                           volume, commission, stamp_tax, period)
        VALUES (?, ?, ?, ?, ?, ?, ?, ?)
    )");
    q.addBindValue(QString::fromStdString(accountId));
    q.addBindValue(QString::fromStdString(record.stockCode));
    q.addBindValue(record.dir == TradeDirection::BUY ? "BUY" : "SELL");
    q.addBindValue(record.price);
    q.addBindValue(record.volume);
    q.addBindValue(record.commission);
    q.addBindValue(record.stampTax);
    q.addBindValue(QString::number(static_cast<int>(record.period)));
    return q.exec();
}

QSqlQuery Database::getTradeRecords(const std::string& accountId) {
    QSqlQuery q(QSqlDatabase::database("main_conn"));
    q.prepare("SELECT * FROM trades WHERE account_id = ? ORDER BY id");
    q.addBindValue(QString::fromStdString(accountId));
    q.exec();
    return q;
}

bool Database::saveTrainingSession(const std::string& accountId,
                                    const std::string& stockCode,
                                    int trainingDays, double returnRate) {
    QSqlQuery q(QSqlDatabase::database("main_conn"));
    q.prepare("INSERT INTO training_sessions (account_id, stock_code, "
              "training_days, return_rate) VALUES (?, ?, ?, ?)");
    q.addBindValue(QString::fromStdString(accountId));
    q.addBindValue(QString::fromStdString(stockCode));
    q.addBindValue(trainingDays);
    q.addBindValue(returnRate);
    return q.exec();
}
