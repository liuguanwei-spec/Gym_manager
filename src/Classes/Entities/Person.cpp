#include "Person.h"
#include <iostream>

void Person::reviseName(const std::string& name){
    name_ = name;
}
void Person::revisePhone(const std::string& phone){
    phone_ = phone;
}
void Person::reviseId(const std::string& id){
    id_ = id;
}