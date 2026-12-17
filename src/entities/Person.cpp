#include "Person.h"

Person::Person(const std::string& name,
               const std::string& id,
               const std::string& phoneNumber)
    : name_(name),
        id_(id),
        phoneNumber_(phoneNumber) {}

// Setter
void Person::setName(const std::string& name) {
    name_ = name;
}

void Person::setId(const std::string& id) {
    id_ = id;
}

void Person::setPhoneNumber(const std::string& phoneNumber) {
    phoneNumber_ = phoneNumber;
}

// Getter
const std::string& Person::getName() const {
    return name_;
}

const std::string& Person::getId() const {
    return id_;
}

const std::string& Person::getPhoneNumber() const {
    return phoneNumber_;
}
