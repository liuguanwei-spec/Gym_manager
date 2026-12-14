#pragma once
#include "Service.h"

class MemberService : private Service {
public:
    explicit MemberService(GymDatabase& database) : Service(database) {}

    nlohmann::json listMembers(const std::string& keyword);
    nlohmann::json removeMember(const std::string& key);
    nlohmann::json listTypes(const std::string& keyword);
    nlohmann::json removeType(const std::string& key);
    nlohmann::json registerMember(const nlohmann::json& body);
    nlohmann::json updateMember(const std::string& key, const nlohmann::json& body);
    nlohmann::json createType(const nlohmann::json& body);
    nlohmann::json updateType(const std::string& key, const nlohmann::json& body);

private:
    static const Directory members;
    static const Directory types;
};
