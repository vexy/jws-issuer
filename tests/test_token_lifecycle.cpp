#include "JWSService.hpp"

#include <cassert>
#include <iostream>
#include <string>

int main() {
    try {
        JWSService jws;

        // 1. Default issue & verify
        {
            const std::string token = jws.issue();
            const auto decoded = jws.verify(token);

            assert(decoded.get_algorithm() == "EdDSA");
            assert(!decoded.get_id().empty());
            std::cout << "[PASS] Default token issued and verified\n";
        }

        // 2. Explicit subject, role, and scopes
        {
            const std::string token = jws.issue("alice", "editor", {"read", "publish"});
            const auto decoded = jws.verify(token, "editor");

            assert(decoded.get_subject() == "alice");
            assert(decoded.get_payload_claim("role").as_string() == "editor");
            std::cout << "[PASS] Explicit claims verified\n";
        }

        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Test setup error: " << e.what() << '\n';
        return 1;
    }
}
