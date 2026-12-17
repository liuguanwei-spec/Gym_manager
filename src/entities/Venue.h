#pragma once

#include <string>

class Venue{
private:
    std::string venueId_;
    std::string venueName_;
    int capacity_;
public:
    Venue(std::string venueId,
        const std::string& venueName,
        int capacity);

    ~Venue() = default;

//Getter
    const std::string& getVenueId() const;
    const std::string& getVenueName() const;
    int getCapacity() const;
//Setter
    void setVenueName(const std::string& venueName);
    void setCapacity(int amount);
//判定是否容纳
    bool canAfford(int number);
};
