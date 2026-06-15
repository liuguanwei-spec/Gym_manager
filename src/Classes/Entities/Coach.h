#pragma once
#include "Person.h"
#include <string>

class Coach : public Person {
private:
    std::string coachId_; // 教练工号

public:
    Coach(const std::string& id, const std::string& name, const std::string& phone, const std::string& coachId);
    ~Coach() override = default;

    void displayInfo() override;

    // Getter 接口供搜索使用
    const std::string& getCoachId() const { return coachId_; }
    const std::string& getCoachName() const { return name_; }
    const std::string& getId() const { return id_; }
    const std::string& getPhone() const { return phone_; }


};
