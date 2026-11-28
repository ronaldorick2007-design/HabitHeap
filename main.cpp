
#include "httplib.h"
#include "json.hpp"

#include <vector>
#include <string>
#include <mutex>
#include <algorithm>
#include <cstdlib>

using json = nlohmann::json;

struct Message {
    int id;
    std::string text;
};

std::vector<Message> messages;
std::mutex mtx;
int nextId = 1;

int main() {
    httplib::Server server;

    server.set_mount_point("/", "./public");

    server.Get("/api/messages", [](const auto&, auto& res) {
        std::lock_guard<std::mutex> lock(mtx);

        json result = json::array();

        for (const auto& m : messages)
            result.push_back({{"id", m.id}, {"text", m.text}});

        res.set_content(result.dump(), "application/json");
    });

    server.Post("/api/messages", [](const auto& req, auto& res) {
        try {
            auto data = json::parse(req.body);
            std::string text = data["text"].template get<std::string>();

            if (text.empty() || text.size() > 500) {
                res.status = 400;
                return;
            }

            std::lock_guard<std::mutex> lock(mtx);

            int id = nextId++;
            messages.push_back({id, text});

            res.set_content(
                json{{"id", id}, {"text", text}}.dump(),
                "application/json"
            );
        }
        catch (...) {
            res.status = 400;
        }
    });

    server.Delete(R"(/api/messages/(\d+))",
        [](const auto& req, auto& res) {
            int id = std::stoi(req.matches[1]);

            std::lock_guard<std::mutex> lock(mtx);

            std::erase_if(messages,
                [id](const Message& m) {
                    return m.id == id;
                });

            res.status = 204;
        });

    int port = std::getenv("PORT")
        ? std::stoi(std::getenv("PORT"))
        : 8080;

    server.listen("0.0.0.0", port);
}
