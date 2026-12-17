#pragma once
#include "entities/Admin.h"
#include "database/Database.h"
#include <optional>

class AdminRepository {
    Database& db_;
public:
    explicit AdminRepository(Database& db) : db_(db) {}
    std::optional<Admin> findByUsername(const std::string& username);
    void insert(const Admin& admin);
};
