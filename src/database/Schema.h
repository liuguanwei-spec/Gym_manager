#pragma once

#include "Database.h"

class Schema {
public:
    // 使用已有连接创建缺失的表和索引. 可重复调用, 不会修改已有表的结构.
    static void initialize(Database& db);
};
