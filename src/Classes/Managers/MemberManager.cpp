#include "MemberManager.h"
#include <random>
#include <algorithm>

std::string MemberManager::generateMemberId(int typePrefix) {
    std::string id = std::to_string(typePrefix);
    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, 9);
    
    for (int i = 0; i < 7; ++i) {
        id += std::to_string(dis(gen));
    }
    return id;
}

bool MemberManager::addMember(int memberType, const std::string& id, const std::string& name, const std::string& phone, double balance) {
    std::string memberId = generateMemberId(memberType);
    memberList_.push_back(std::make_unique<Member>(id, name, phone, memberId, balance));
    return true;
}

bool MemberManager::loadExistingMember(const std::string& memberId, const std::string& id, const std::string& name, const std::string& phone, double balance) {
    memberList_.push_back(std::make_unique<Member>(id, name, phone, memberId, balance));
    return true;
}

const std::vector<std::unique_ptr<Member>>& MemberManager::getAllMembers() const {
    return memberList_;
}

std::vector<Member*> MemberManager::searchMembers(const std::string& keyword) const {
    std::vector<Member*> results;
    for(const auto& member : memberList_){
        if(member->getId().find(keyword) != std::string::npos || 
           member->getName().find(keyword) != std::string::npos || 
           member->getMemberId().find(keyword) != std::string::npos ||
           member->getPhone().find(keyword) != std::string::npos){
            results.push_back(member.get());
        }
    }
    return results;
}

bool MemberManager::deleteMember(Member* memberPtr) {
    auto it = std::find_if(memberList_.begin(), memberList_.end(),
        [memberPtr](const std::unique_ptr<Member>& m) { return m.get() == memberPtr; });
    if(it != memberList_.end()){
        memberList_.erase(it);
        return true;
    }
    return false;
}
