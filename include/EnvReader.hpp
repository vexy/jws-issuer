#pragma once

#include <fstream>
#include <optional>
#include <string>
#include <unordered_map>

class EnvReader {
private:
    const std::string envPath = ".env";
    std::unordered_map<std::string, std::string> vars_;

public:
    explicit EnvReader() {
        std::ifstream file(envPath);
        std::string line;

        while (std::getline(file, line)) {
            if (line.empty() || line[0] == '#') {
                continue;
            }

            auto eq = line.find('=');
            if (eq == std::string::npos || eq == 0) {
                continue;
            }

            vars_[line.substr(0, eq)] = line.substr(eq + 1);
        }
    }

    std::optional<std::string> get(const std::string& key) const {
        auto it = vars_.find(key);
        if (it != vars_.end()) {
            return it->second;
        }
        return std::nullopt;
    }

    std::string get_or(const std::string& key, const std::string& default_val) const {
        auto it = vars_.find(key);
        return (it != vars_.end()) ? it->second : default_val;
    }
};
