#pragma once
#include "Member.h"
#include <vector>
#include <memory>
#include <string>

class MemberManager {
private:
    std::vector<std::unique_ptr<Member>> memberList_;
    std::string generateMemberId(int typePrefix); 

public:
    MemberManager() = default;
    ~MemberManager() = default;

    MemberManager(const MemberManager&) = delete;
    MemberManager& operator=(const MemberManager&) = delete;

    bool addMember(int memberType, const std::string& id, const std::string& name, const std::string& phone, double balance);
    bool loadExistingMember(const std::string& memberId, const std::string& id, const std::string& name, const std::string& phone, double balance);
    const std::vector<std::unique_ptr<Member>>& getAllMembers() const;
    std::vector<Member*> searchMembers(const std::string& keyword) const;
    bool deleteMember(Member* memberPtr);
};
