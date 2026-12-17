#include "Coach.h"

Coach::Coach(const std::string& id,
               const std::string& name,
               const std::string& phone,
               const std::string& coachId)
    : Person(name, id, phone),
      coachId_(coachId) {}

const std::string& Coach::getIdentifier() const {
    return coachId_;
}

const std::string& Coach::getCoachId() const {
    return coachId_;
}
