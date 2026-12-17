#pragma once

#include "repositories/MemberRepository.h"
#include "entities/Recharge.h"
#include "repositories/MemberTypeRepository.h"

class MemberService {
    Database& db_;
    MemberRepository members_;
    MemberTypeRepository types_;
    void validate(const Member& member);

public:
    explicit MemberService(Database& db);
    void registerMember(const Member& member, std::optional<Recharge> initial = std::nullopt);
    void updateMember(const Member& member);
    void deleteMember(const std::string& memberId);
    Member getMember(const std::string& memberId);
    std::vector<Member> getAllMembers();
    void addMemberType(const MemberType& type);
    void updateMemberType(const MemberType& type);
    void deleteMemberType(int typeId);
    MemberType getMemberType(int typeId);
    std::vector<MemberType> getAllMemberTypes();
};
