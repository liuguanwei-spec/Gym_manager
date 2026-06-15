# 健身房会员管理系统 (Gym VIP Management System)

本项目是一个基于 C++14/17 标准开发的健身房终端管理系统。系统涵盖了会员的办卡、充值、扣费（购买课程），以及健身房教练与课程资源的增删改查。采用面向对象的设计思想，分离了 UI 交互、业务逻辑和数据实体。

## ⚙️ 编译与运行

项目根目录下提供了快捷脚本：
- **build.bat**: 自动构建目录并调用 CMake 进行编译。
- **run.bat**: 直接启动已编译好的可执行程序。

## 📊 系统架构设计

### 1. 业务交互流程图

`mermaid
graph TD
    A([程序启动 main.exe]) --> B[显示主菜单 ConsoleUI::showMainMenu]
    B -->|调用 loadData| C{加载本地数据}
    C --> D[等待用户选择]
    
    D -->|选择 1| E[会员管理模块 showMemberMenu]
    D -->|选择 2| F[课程管理模块 showCourseMenu]
    D -->|选择 3| G[教练管理模块 showCoachMenu]
    D -->|选择 0| H[保存数据 saveData]
    
    H --> I([系统退出])

    E --> E1[添加会员 promptAddMember]
    E --> E2[搜索与修改会员 promptReviseMemberInfo]
    E --> E3[购买课程扣费 promptBuyCourse]
    
    F --> F1[添加课程 promptAddCourse]
    F --> F2[修改与删除课程 promptSearchAndReviseCourse]

    G --> G1[添加教练 promptAddCoach]
    G --> G2[修改与删除教练 promptSearchAndReviseCoach]

    E1 -.-> M1[MemberManager::addMember]
    E2 -.-> M2[MemberManager::searchMembers 等 API]
    E3 -.-> M4[Member::deductBalance]
    
    F1 -.-> C1[CourseManager::addCourse]
    F2 -.-> C2[CourseManager::searchCourses 等 API]
    
    G1 -.-> Co1[CoachManager::addCoach]
    G2 -.-> Co2[CoachManager::searchCoaches 等 API]
`

### 2. 类层级类图 (UML)

`mermaid
classDiagram
    class ConsoleUI {
        -MemberManager memberManager_
        -CourseManager courseManager_
        -CoachManager coachManager_
        +showMainMenu()
        +loadData()
        +saveData()
    }

    class MemberManager {
        -vector~unique_ptr~Member~~ memberList_
        +addMember(...)
        +searchMembers(...)
    }

    class CourseManager {
        -vector~unique_ptr~Course~~ courseList_
        +addCourse(...)
        +searchCourses(...)
    }

    class CoachManager {
        -vector~unique_ptr~Coach~~ coachList_
        +addCoach(...)
        +searchCoaches(...)
    }

    class Person {
        <<abstract>>
        #string id_
        #string name_
        #string phone_
        +displayInfo()*
    }

    class Member {
        #string memberId_
        -double balance_
        +displayInfo()
        +recharge()
        +deductBalance()
    }

    class Coach {
        -string coachId_
        +displayInfo()
    }

    class Course {
        #string name_
        #string courseNumber_
        -double price_
    }
    
    ConsoleUI *-- MemberManager
    ConsoleUI *-- CourseManager
    ConsoleUI *-- CoachManager
    MemberManager *-- Member
    CourseManager *-- Course
    CoachManager *-- Coach
    Person <|-- Member
    Person <|-- Coach
`
