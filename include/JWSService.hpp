#pragma once

#include "EnvReader.hpp"
#include <jwt-cpp/jwt.h>

#include <chrono>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

/**
 * @brief Service for issuing and verifying EdDSA (Ed25519) JSON Web Signatures (JWS).
*/
class JWSService {
public:
    /**
     * @brief Constructs a JWSService instance and loads configuration and PEM keys.
     *
     * Reads `JWS_ISSUER`, `JWS_SUBJECT`, `JWS_ROLE`, `PRIVATE_KEY_PATH`, and
     * `PUBLIC_KEY_PATH` from the provided environment reader.
     *
     * @param env Environment reader instance (defaults to loading `.env`).
     * @throws std::runtime_error If either PEM key file cannot be opened.
    */
    explicit JWSService(const EnvReader& env = EnvReader{}) :
        private_key_(read_pem_file(env.get_or("PRIVATE_KEY_PATH", "private_key.pem"))),
        public_key_(read_pem_file(env.get_or("PUBLIC_KEY_PATH", "public_key.pem"))),
        issuer_(env.get_or("JWS_ISSUER", "jws-mac-demo")),
        default_subject_(env.get_or("JWS_SUBJECT", "demo-user")),
        default_role_(env.get_or("JWS_ROLE", "admin")) {}

    /**
     * @brief Issues a signed Ed25519 JWS token with explicit subject and role claims.
     *
     * @param subject Token subject (`sub` claim).
     * @param role User role (`role` custom claim).
     * @param ttl Time-to-live duration before token expiration (defaults to 10 minutes).
     * @return Compact serialized JWS string (`header.payload.signature`).
    */
    std::string issue(std::chrono::seconds ttl = std::chrono::minutes{10}) const {
        return issue(default_subject_, default_role_, ttl);
    }

    /**
     * @brief Issues a signed Ed25519 JWS token using default subject and role from `.env`.
     *
     * @param ttl Time-to-live duration before token expiration (defaults to 10 minutes).
     * @return Compact serialized JWS string (`header.payload.signature`).
    */
    std::string issue(const std::string& subject,
                      const std::string& role,
                      std::chrono::seconds ttl = std::chrono::minutes{10}) const {
        const auto now = std::chrono::system_clock::now();

        return jwt::create()
            .set_type("JWS")
            .set_issuer(issuer_)
            .set_subject(subject)
            .set_issued_at(now)
            .set_expires_at(now + ttl)
            .set_payload_claim("role", jwt::claim(role))
            .sign(jwt::algorithm::ed25519{public_key_, private_key_});
    }

    /**
     * @brief Decodes and verifies a JWS token's signature, expiration, issuer, and role.
     *
     * @param token Compact serialized JWS string to verify.
     * @param expected_role Expected value of the `role` claim.
     * @return Decoded JWT object containing verified header and payload claims.
     * @throws jwt::error::token_verification_exception If signature, expiry, or claims fail validation.
     * @throws std::invalid_argument If the token format is malformed.
     */
    auto verify(const std::string& token, const std::string& expected_role) const {
        auto decoded = jwt::decode(token);

        auto verifier = jwt::verify()
            .with_issuer(issuer_)
            .with_claim("role", jwt::claim(expected_role))
            .allow_algorithm(jwt::algorithm::ed25519{public_key_});

        verifier.verify(decoded);
        return decoded;
    }

    /**
     * @brief Decodes and verifies a JWS token against the configured issuer and default role.
     *
     * @param token Compact serialized JWS string to verify.
     * @return Decoded JWT object containing verified header and payload claims.
     * @throws jwt::error::token_verification_exception If signature, expiry, or claims fail validation.
     * @throws std::invalid_argument If the token format is malformed.
     */
    auto verify(const std::string& token) const {
        return verify(token, default_role_);
    }

private:
    std::string private_key_;
    std::string public_key_;
    std::string issuer_;
    std::string default_subject_;
    std::string default_role_;

    std::string read_pem_file(const std::string& path) const {
        std::ifstream file(path);
        if (!file.is_open()) {
            throw std::runtime_error("Failed to open key file: " + path);
        }
        std::stringstream buffer;
        buffer << file.rdbuf();
        return buffer.str();
    }
};
