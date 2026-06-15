#pragma once
#include "../Entities/Coach.h"
#include <memory>
#include <vector>
class CoachManager
{
private:
    std::vector<std::unique_ptr<Coach>> coachList_;
public:
    CoachManager()=default;
    ~CoachManager()=default;
    
    CoachManager(const CoachManager&) = delete;
    CoachManager& operator=(const CoachManager&) = delete;

    std::vector<Coach*> searchCoaches(const std::string& keyword) const;
    
    bool deleteCoach(Coach* coachPtr);
    bool addCoach(const std::string& id, const std::string& name, const std::string& phone, const std::string& coachId);

    const std::vector<std::unique_ptr<Coach>>& getAllCoaches() const;
};
