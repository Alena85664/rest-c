#pragma once
// ============================================================================
// Публичные и административные эндпоинты.
// ============================================================================

#include <string>
#include <cmath>
#include <numeric>
#include <algorithm>
#include <vector>
#include <map>
#include "../lib/httplib.h"
#include "../database.hpp"
#include "../json.hpp"
#include "../crypto.hpp"
#include "auth.hpp"
#include "../modules/individual/variant_main.hpp"

namespace Public {
    using namespace std;
    using namespace httplib;

    inline void init_routes(Server& svr) {

        // ─── 1. Счётчики ────────────────────────────────────────────────────
        svr.Get("/api/v1.1/counters", [](const Request&, Response& res) {
            auto count = [](const string& q) {
                auto r = db_row(q);
                return r.empty() ? 0LL : stoll(r[0]);
            };
            JObj o;
            o.int_("total_accounts",          count("SELECT COUNT(*) FROM users;"));
            o.int_("successful_calculations", count("SELECT COUNT(*) FROM works;"));
            o.int_("failed_validations",      count("SELECT COUNT(*) FROM works WHERE result_json LIKE '%error%';"));
            res.set_content(o.str(), "application/json");
        });

        // ─── 2. Публичная история ───────────────────────────────────────────
        svr.Get("/api/v1.1/history", [](const Request& req, Response& res) {
            int limit = MAX_HISTORY_LIMIT;
            if (req.has_param("limit")) {
                try { limit = min(stoi(req.get_param_value("limit")), limit); } catch (...) {}
            }
            JArr arr;
            for (auto& r : db_all(
                "SELECT w.id,u.username,w.datetime,w.input_json,w.result_json "
                "FROM works w JOIN users u ON w.user_id=u.id "
                "ORDER BY w.id DESC LIMIT " + to_string(limit) + ";")) {
                     std::cout << "\n[HISTORY DEBUG]"
                               << "\nID: " << r[0]
                               << "\nINPUT: " << r[3]
                               << "\nRESULT: " << r[4]
                               << "\nRESULT SIZE: " << r[4].size()
                               << std::endl;
                JObj o;
                o.int_("id", stoll(r[0]));
                o.str("username", r[1]);
                o.str("datetime", r[2]);
                o.raw("input", r[3]);
                o.raw("result", r[4]);
                arr.add(o.str());
            }
            res.set_content(arr.str(), "application/json");
        });

        svr.Get("/api/v1.1/admin/stats", [](const Request& req, Response& res) {
            string role, name;
            if (!Auth::auth(req, role, name)) { res.status = 401; return; }

            // П.3: понятное сообщение при 403 (вместо пустого тела)
            if (!Auth::admin(role)) {
                res.status = 403;
                JObj o;
                o.str("error", "Вам недоступен текущий раздел в соответствии с политикой ИБ");
                res.set_content(o.str(), "application/json");
                return;
            }

            JArr arr;
            for (auto& r : db_all(
                "SELECT id,datetime,status,message FROM logs "
                "ORDER BY id DESC LIMIT " + to_string(MAX_HISTORY_LIMIT) + ";")) {
                JObj o;
                o.int_("id", stoll(r[0]));
                o.str("datetime", r[1]);
                o.str("status", r[2]);
                o.str("message", r[3]);
                arr.add(o.str());
            }
            res.set_content(arr.str(), "application/json");
        });
     }
}