#include "CoachManager.h"
#include <algorithm>

std::vector<Coach*> CoachManager::searchCoaches(const std::string& keyword) const{
    std::vector<Coach*> result;
    for(const auto& coach :coachList_){
        if(coach->getCoachId().find(keyword) !=std::string::npos ||
            coach->getName().find(keyword) !=std::string::npos ||
            coach->getId().find(keyword) != std::string::npos ||
            coach->getPhone().find(keyword) != std::string::npos){
            result.push_back(coach.get());
        }
    }
    return result;
}
    
bool CoachManager::deleteCoach(Coach* coachPtr){
    auto it = std::find_if(coachList_.begin(),coachList_.end()
        ,[coachPtr](const std::unique_ptr<Coach>& c){return c.get() == coachPtr;});
        if(it != coachList_.end()){
            coachList_.erase(it);
            return true;
        }
        return false;
}

bool CoachManager::addCoach(const std::string& id, const std::string& name, const std::string& phone, const std::string& coachId){
    coachList_.push_back(std::make_unique<Coach>(id, name, phone, coachId));
    return true;
}

const std::vector<std::unique_ptr<Coach>>& CoachManager::getAllCoaches() const {
    return coachList_;
}

