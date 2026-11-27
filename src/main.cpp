#include "JWSService.hpp"

#include <iostream>
#include <string>

int main() {
    try {
        // Initializes from .env and loads PEM keys automatically
        JWSService jws;

        // 1. Issue a new EdDSA (Ed25519) JWS token using .env defaults
        const std::string token = jws.issue();
        std::cout << "Generated JWS token:\n" << token << "\n\n";

        // 2. Verify signature, issuer, expiration, and role claim
        const auto decoded = jws.verify(token);

        std::cout << "Verification succeeded!\n";
        std::cout << "Header algorithm: " << decoded.get_algorithm() << "\n";

        std::cout << "Claims:\n";
        for (const auto& [key, val] : decoded.get_payload_json()) {
            std::cout << "\t" << key << " = " << val << '\n';
        }

    } catch (const std::exception& e) {
        std::cerr << "Error occurred: " << e.what() << '\n';
        return 1;
    }

    return 0;
}