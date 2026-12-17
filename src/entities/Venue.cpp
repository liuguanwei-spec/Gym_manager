#include "Venue.h"
#include <stdexcept>


Venue::Venue(std::string venueId,
        const std::string& venueName,
        int capacity)
        :venueId_(venueId),
        venueName_(venueName),
        capacity_(capacity)
        {
            if(capacity < 1){
                throw std::invalid_argument("容量必须大于等于1");
            }
        }

const std::string& Venue::getVenueId() const {
    return venueId_;
}
const std::string& Venue::getVenueName() const {
    return venueName_;
}
int Venue::getCapacity() const {
    return capacity_;
}
//Setter
void Venue::setVenueName(const std::string& venueName) {
    venueName_ = venueName;
}
void Venue::setCapacity(int amount) {
    if (amount < 1) {
        throw std::invalid_argument("容量必须大于等于1");
    }
    capacity_ = amount;
}

bool Venue::canAfford(int number) {
    if (number < 0){
        throw std::invalid_argument("人数不能小于0");
    }
    return number <= capacity_;
}
