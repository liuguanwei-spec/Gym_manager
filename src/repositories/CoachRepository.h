#pragma once

#include "database/Database.h"
#include "entities/Coach.h"
#include <cstdint>
#include <optional>
#include <vector>

class CoachRepository {
    Database& db_;

public:
    explicit CoachRepository(Database& db);
    void insert(const Coach& value);
    std::optional<Coach> findById(const std::string& coachId);
    std::vector<Coach> findAll();
    void update(const Coach& value);
    void remove(const std::string& coachId);
    std::optional<Coach> findByPhone(const std::string& phone);
};
