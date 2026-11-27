#include "EnvReader.hpp"
#include <jwt-cpp/jwt.h>

#include <chrono>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

std::string load_key(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("Failed to open file: " + path);
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

int main() {
    // load .env configurations
    EnvReader env_reader;

    std::string priv_path = env_reader.get_or("PRIVATE_KEY_PATH", "private_key.pem");
    std::string pub_path  = env_reader.get_or("PUBLIC_KEY_PATH", "public_key.pem");
    std::string issuer    = env_reader.get_or("JWS_ISSUER", "jws-mac-demo");

    // load keys
    const std::string& private_key = load_key(priv_path);
    const std::string& public_key  = load_key(pub_path);

    // setup JWT params and timings
    const std::string& subject = "demo-user";
    const auto now = std::chrono::system_clock::now();
    const auto expiry = now + std::chrono::minutes{10};

    try {
        // Create JWS using EdDSA (Ed25519) algorithm
        std::string token = jwt::create()
            .set_type("JWS")
            .set_issuer(issuer)
            .set_subject(subject)
            .set_issued_at(now)
            .set_expires_at(expiry)
            .set_payload_claim("role", jwt::claim(std::string("admin")))    //TODO: load from .env or setup
            .sign(jwt::algorithm::ed25519{public_key, private_key});

        std::cout << "Generated JWS token:\n" << token << "\n\n";

        // Decode JWS token
        auto decoded = jwt::decode(token);

        // Create JWT verifier
        auto verifier = jwt::verify()
            .with_issuer(issuer)
            .with_claim("role", jwt::claim(std::string("admin")))
            .allow_algorithm(jwt::algorithm::ed25519{public_key});

        verifier.verify(decoded);

        std::cout << "Verification succeeded!\n";
        std::cout << "Header algorithm: " << decoded.get_algorithm() << "\n";

        std::cout << "Claims:\n";
        for (const auto& [key, val] : decoded.get_payload_json()) {
            std::cout << "\t" << key << " = " << val << '\n';
        }

    } catch (const std::exception& e) {
        std::cerr << "Error occured: " << e.what() << '\n';
        return 1;
    }

    return 0;
}
