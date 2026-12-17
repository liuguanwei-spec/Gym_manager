#pragma once

#include "Person.h"

class Coach : public Person {
private:
    std::string coachId_;

public:
    Coach(const std::string& id,
           const std::string& name,
           const std::string& phone,
           const std::string& coachId);

    const std::string& getIdentifier() const override;

    const std::string& getCoachId() const;
};
