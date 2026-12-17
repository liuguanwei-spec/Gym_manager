#pragma once
#include "database/Database.h"

class ApiServer {
    Database& db_;
public:
    explicit ApiServer(Database& db) : db_(db) {}
    void run(int port);
};
