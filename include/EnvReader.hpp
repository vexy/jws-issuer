#pragma once

#include <fstream>
#include <optional>
#include <string>
#include <unordered_map>

class EnvReader {
private:
    std::unordered_map<std::string, std::string> vars_;

public:
    explicit EnvReader(const std::string& envPath = ".env") {
        std::ifstream file(envPath);
        std::string line;

        while (std::getline(file, line)) {
            // skip comments and empty lines
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            if (line.empty() || line.front() == '#') {
                continue;
            }

            auto equal_position = line.find('=');
            if (equal_position == std::string::npos || equal_position == 0) {
                continue;
            }

            // extract keys and values
            std::string key = line.substr(0, equal_position);
            std::string value = line.substr(equal_position + 1);

            vars_[key] = value;
        }
    }

    std::optional<std::string> get(const std::string& key) const {
        auto it = vars_.find(key);
        return (it != vars_.end()) ? std::optional<std::string>{it->second} : std::nullopt;
    }

    std::string get_or(const std::string& key, const std::string& default_val) const {
        auto it = vars_.find(key);
        return (it != vars_.end()) ? it->second : default_val;
    }
};