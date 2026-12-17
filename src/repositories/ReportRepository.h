#pragma once
#include "database/Database.h"

// 只读联表查询, 写操作统一经过 Service.
class ReportRepository {
    Database& db_;
public:
    explicit ReportRepository(Database& db) : db_(db) {}
    Database::Result members();
    Database::Result memberTypes();
    Database::Result coaches();
    Database::Result venues();
    Database::Result courses();
    Database::Result recharges(const std::string& memberId);
    Database::Result purchases(const std::string& memberId);
    Database::Result credits(const std::string& memberId);
    Database::Result schedules();
    Database::Result bookings(const std::string& memberId);
    Database::Result totals();
    Database::Result daily();
    Database::Result upcoming();
    Database::Result recentPurchases();
};
