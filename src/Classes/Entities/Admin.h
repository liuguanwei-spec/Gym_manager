#pragma once

#include "Person.h"

/*管理员类*/
// 当前已重构为纯实体类，界面交互移交 ConsoleUI，业务管理移交对应的 Manager
// 未来可以在此添加管理员登录账号、密码、权限级别等属性

class Admin{
private:

public:
    Admin()=default;
    ~Admin() = default; 
    
    // 禁用拷贝构造和拷贝赋值，防止因浅拷贝导致的双重释放(Double Free)
    Admin(const Admin&) = delete;
    Admin& operator=(const Admin&) = delete;
};