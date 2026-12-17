#pragma once

#include "database/Database.h"
#include "entities/Venue.h"
#include <cstdint>
#include <optional>
#include <vector>

class VenueRepository {
    Database& db_;

public:
    explicit VenueRepository(Database& db);
    void insert(const Venue& value);
    std::optional<Venue> findById(const std::string& venueId);
    std::vector<Venue> findAll();
    void update(const Venue& value);
    void remove(const std::string& venueId);
};
