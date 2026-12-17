#pragma once

#include <string>

class Person {
private:
    std::string name_;
    std::string id_;
    std::string phoneNumber_;

public:
    Person(const std::string& name,
           const std::string& id,
           const std::string& phoneNumber);

    virtual ~Person() = default;
    virtual const std::string& getIdentifier() const = 0;

    // Setter
    void setName(const std::string& name);
    void setId(const std::string& id);
    void setPhoneNumber(const std::string& phoneNumber);

    // Getter
    const std::string& getName() const;
    const std::string& getId() const;
    const std::string& getPhoneNumber() const;
};
