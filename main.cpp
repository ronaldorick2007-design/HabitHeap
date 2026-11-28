#include "httplib.h"
#include "json.hpp"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

using json = nlohmann::json;
using Clock = std::chrono::steady_clock;

struct Client { std::string name; Clock::time_point seen; };
struct Message { int id; std::string from, text; };

std::mutex mu;
std::vector<Client> clients;
std::vector<Message> messages;
int next_id = 1;
Clock::time_point last_activity = Clock::now();
std::atomic<bool> shutting_down{false};

int env_int(const char* key, int fallback) {
    const char* value = std::getenv(key);
    if (!value) return fallback;
    try { return std::max(0, std::stoi(value)); } catch (...) { return fallback; }
}

bool authorized(const httplib::Request& req) {
    const char* secret = std::getenv("CHAT_PASSWORD");
    return secret && *secret &&
           req.get_header_value("Authorization") == std::string("Bearer ") + secret;
}

bool valid_client(const std::string& name) {
    return name == "CLIENT-1" || name == "CLIENT-2";
}

void touch(const std::string& name) {
    auto now = Clock::now();
    last_activity = now;
    auto it = std::find_if(clients.begin(), clients.end(),
        [&](const Client& c) { return c.name == name; });
    if (it != clients.end()) it->seen = now;
}

int main() {
    if (!std::getenv("CHAT_PASSWORD") || !*std::getenv("CHAT_PASSWORD")) {
        return 1; // Fail closed: never start without a configured secret.
    }

    httplib::Server server;
    server.set_payload_max_length(4096);
    server.set_read_timeout(5, 0);
    server.set_write_timeout(5, 0);
    server.set_keep_alive_max_count(2);
    server.set_keep_alive_timeout(2);

    server.Get("/health", [](const auto&, auto& res) {
        res.set_content("ok", "text/plain");
    });

    server.Post("/connect", [&](const auto& req, auto& res) {
        if (!authorized(req)) { res.status = 401; return; }
        try {
            auto j = json::parse(req.body);
            std::string name = j.at("client").get<std::string>();
            if (!valid_client(name)) { res.status = 400; return; }
            std::lock_guard<std::mutex> lock(mu);
            auto it = std::find_if(clients.begin(), clients.end(),
                [&](const Client& c) { return c.name == name; });
            if (it != clients.end()) { res.status = 409; return; }
            if (clients.size() >= 2) { res.status = 429; return; }
            clients.push_back({name, Clock::now()});
            last_activity = Clock::now();
            res.set_content(R"({"status":"connected"})", "application/json");
        } catch (...) { res.status = 400; }
    });

    server.Post("/send", [&](const auto& req, auto& res) {
        if (!authorized(req)) { res.status = 401; return; }
        try {
            auto j = json::parse(req.body);
            std::string name = j.at("client").get<std::string>();
            std::string text = j.at("text").get<std::string>();
            if (!valid_client(name) || text.empty() || text.size() > 100) {
                res.status = 400; return;
            }
            std::lock_guard<std::mutex> lock(mu);
            auto it = std::find_if(clients.begin(), clients.end(),
                [&](const Client& c) { return c.name == name; });
            if (it == clients.end()) { res.status = 403; return; }
            touch(name);
            messages.push_back({next_id++, name, text});
            if (messages.size() > 200) messages.erase(messages.begin(), messages.begin() + 100);
            res.set_content(R"({"status":"sent"})", "application/json");
        } catch (...) { res.status = 400; }
    });

    server.Get("/messages", [&](const auto& req, auto& res) {
        if (!authorized(req)) { res.status = 401; return; }
        std::string name = req.get_param_value("client");
        int after = 0;
        try { if (req.has_param("after")) after = std::stoi(req.get_param_value("after")); }
        catch (...) { res.status = 400; return; }
        std::lock_guard<std::mutex> lock(mu);
        auto it = std::find_if(clients.begin(), clients.end(),
            [&](const Client& c) { return c.name == name; });
        if (it == clients.end()) { res.status = 403; return; }
        touch(name);
        json out = json::array();
        for (const auto& m : messages)
            if (m.id > after) out.push_back({{"id",m.id},{"from",m.from},{"text",m.text}});
        res.set_content(out.dump(), "application/json");
    });

    server.Post("/disconnect", [&](const auto& req, auto& res) {
        if (!authorized(req)) { res.status = 401; return; }
        try {
            auto j = json::parse(req.body);
            std::string name = j.at("client").get<std::string>();
            std::lock_guard<std::mutex> lock(mu);
            clients.erase(std::remove_if(clients.begin(), clients.end(),
                [&](const Client& c) { return c.name == name; }), clients.end());
            last_activity = Clock::now();
            res.status = 204;
        } catch (...) { res.status = 400; }
    });

    int idle_seconds = env_int("IDLE_TIMEOUT_SECONDS", 0);
    std::thread idle_watch([&] {
        while (!shutting_down.load()) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
            bool should_stop = false;
            {
                std::lock_guard<std::mutex> lock(mu);
                auto now = Clock::now();
                clients.erase(std::remove_if(clients.begin(), clients.end(),
                    [&](const Client& c) { return now - c.seen > std::chrono::seconds(60); }),
                    clients.end());
                should_stop = idle_seconds > 0 && clients.empty() &&
                    now - last_activity > std::chrono::seconds(idle_seconds);
            }
            if (should_stop) {
                shutting_down = true;
                server.stop();
                break;
            }
        }
    });

    int port = env_int("PORT", 8080);
    server.listen("0.0.0.0", port);
    shutting_down = true;
    if (idle_watch.joinable()) idle_watch.join();
}
