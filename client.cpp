#include <curl/curl.h>
#include <iostream>\n#include <algorithm>\n#include <atomic>
#include <string>
#include <thread>
#include <chrono>
#include "json.hpp"

using json = nlohmann::json;

size_t write_cb(char* p, size_t s, size_t n, void* out) {
    static_cast<std::string*>(out)->append(p, s*n);
    return s*n;
}

std::string request(const std::string& base, const std::string& path,
                    const std::string& password, const std::string& method,
                    const std::string& body = "") {
    CURL* c = curl_easy_init();
    std::string response;
    if (!c) return "";
    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, ("Authorization: Bearer " + password).c_str());
    headers = curl_slist_append(headers, "Content-Type: application/json");
    curl_easy_setopt(c, CURLOPT_URL, (base + path).c_str());
    curl_easy_setopt(c, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, write_cb);
    curl_easy_setopt(c, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT, 5L);
    curl_easy_setopt(c, CURLOPT_TIMEOUT, 10L);
    curl_easy_setopt(c, CURLOPT_SSL_VERIFYPEER, 1L);
    curl_easy_setopt(c, CURLOPT_SSL_VERIFYHOST, 2L);
    if (method == "POST") {
        curl_easy_setopt(c, CURLOPT_POST, 1L);
        curl_easy_setopt(c, CURLOPT_POSTFIELDS, body.c_str());
    }
    else if (method == "DELETE") curl_easy_setopt(c, CURLOPT_CUSTOMREQUEST, "DELETE");
    CURLcode rc = curl_easy_perform(c);
    long status = 0;
    curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &status);
    curl_slist_free_all(headers);
    curl_easy_cleanup(c);
    if (rc != CURLE_OK || status < 200 || status >= 300) {
        std::cerr << "Request failed (HTTP " << status << "): "
                  << (rc == CURLE_OK ? response : curl_easy_strerror(rc)) << "\n";
        return "";
    }
    return response;
}

int main(int argc, char** argv) {
    if (argc != 2 || (std::string(argv[1]) != "1" && std::string(argv[1]) != "2")) {
        std::cerr << "Usage: ./client 1  OR  ./client 2\n"; return 1;
    }
    std::string name = std::string("CLIENT-") + argv[1];
    std::string base, password;
    std::cout << "Server URL (https://your-service.onrender.com): ";
    std::getline(std::cin, base);
    while (!base.empty() && base.back() == '/') base.pop_back();
    std::cout << "Shared password: ";
    std::getline(std::cin, password);
    if (base.rfind("https://", 0) != 0) {
        std::cerr << "Use HTTPS.\n"; return 1;
    }

    if (request(base, "/connect", password, "POST",
                json{{"client",name}}.dump()).empty()) return 1;
    std::cout << "Connected as " << name << ". Max 100 characters. Type /quit to exit.\n";

    int last = 0;
    std::atomic<bool> running{true};
    std::thread reader([&] {
        while (running) {
            auto raw = request(base, "/messages?client=" + name + "&after=" +
                               std::to_string(last), password, "GET");
            if (!raw.empty()) {
                try {
                    for (auto& m : json::parse(raw)) {
                        last = std::max(last, m["id"].get<int>());
                        if (m["from"] != name)
                            std::cout << "\n" << m["from"] << ": " << m["text"] << "\n> " << std::flush;
                    }
                } catch (...) {}
            }
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    });

    std::string line;
    while (running && std::getline(std::cin, line)) {
        if (line == "/quit") break;
        if (line.empty()) continue;
        if (line.size() > 100) {
            std::cout << "Maximum 100 characters.\n> "; continue;
        }
        auto result = request(base, "/send", password, "POST",
                              json{{"client",name},{"text",line}}.dump());
        if (!result.empty()) std::cout << "Sent.\n";
        std::cout << "> " << std::flush;
    }
    running = false;
    request(base, "/disconnect", password, "POST", json{{"client",name}}.dump());
    if (reader.joinable()) reader.join();
}
