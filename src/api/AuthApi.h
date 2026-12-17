#pragma once
#include "Json.h"
#include "services/AuthService.h"

namespace httplib { struct Request; struct Response; }

class AuthApi {
    AuthService service_;
public:
    explicit AuthApi(Database& db) : service_(db) {}
    bool isAdmin(const httplib::Request& req);
    bool allowed(const httplib::Request& req);
    api::Json process(const httplib::Request& req, httplib::Response& res, const api::Json& body);
};
