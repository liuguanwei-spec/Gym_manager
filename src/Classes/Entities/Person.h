#pragma once
 #include <string>

 //抽象基类

class Person{
protected:
    std::string id_;
    std::string name_;
    std::string phone_;
public:
    Person(const std::string& id,const std::string&name,const std::string&phone)
    :id_(id),name_(name),phone_(phone){}

    virtual ~Person(){}

    virtual void displayInfo() =0;

    const std::string& getName() const {return name_;}
    const std::string& getId() const {return id_;}
    const std::string& getPhone() const {return phone_;}
    void reviseName(const std::string& name);
    void revisePhone(const std::string& phone);
    void reviseId(const std::string& id);

};
