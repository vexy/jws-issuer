#pragma once

#include "EnvReader.hpp"
#include <jwt-cpp/jwt.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <random>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>

/**
 * @brief Service for issuing and verifying EdDSA (Ed25519) JSON Web Signatures (JWS)
 *        with zero-downtime key rotation support.
 */
class JWSService {
public:
    /**
     * @brief Constructs a JWSService instance and loads active and optional previous PEM keys.
     *
     * Reads `JWS_ISSUER`, `JWS_AUDIENCE`, `JWS_KEY_ID`, `JWS_SUBJECT`, `JWS_ROLE`,
     * `PRIVATE_KEY_PATH`, `PUBLIC_KEY_PATH`, and optional `PREVIOUS_KEY_ID` /
     * `PREVIOUS_PUBLIC_KEY_PATH` from the provided environment reader.
     *
     * If `PREVIOUS_PUBLIC_KEY_PATH` does not exist on disk (for example, after a retired
     * key has been deleted), it is safely ignored without failing construction.
     *
     * @param env Environment reader instance (defaults to loading `.env`).
     * @throws std::runtime_error If an active PEM key file cannot be opened.
     */
    explicit JWSService(const EnvReader& env = EnvReader{})
        : issuer_(env.get_or("JWS_ISSUER", "jws-mac-demo")),
          audience_(env.get_or("JWS_AUDIENCE", "jws-client-api")),
          key_id_(env.get_or("JWS_KEY_ID", "ed25519-key-1")),
          has_explicit_kid_(!env.get_or("JWS_KEY_ID", "").empty()),
          default_subject_(env.get_or("JWS_SUBJECT", "demo-user")),
          default_role_(env.get_or("JWS_ROLE", "admin")),
          private_key_(read_pem_file(env.get_or("PRIVATE_KEY_PATH", "private_key.pem"))),
          public_key_(read_pem_file(env.get_or("PUBLIC_KEY_PATH", "public_key.pem"))) {

        // Register active public key by kid
        public_keys_[key_id_] = public_key_;

        // Optionally register previous public key for zero-downtime rotation overlap
        const std::string prev_kid = env.get_or("PREVIOUS_KEY_ID", "");
        const std::string prev_pub_path = env.get_or("PREVIOUS_PUBLIC_KEY_PATH", "");
        if (!prev_kid.empty() && !prev_pub_path.empty() && prev_kid != key_id_ &&
            std::filesystem::exists(prev_pub_path)) {
            public_keys_[prev_kid] = read_pem_file(prev_pub_path);
        }

        // Allow default fallback kid when JWS_KEY_ID is omitted in a secondary service instance
        if (!public_keys_.contains("ed25519-key-1")) {
            public_keys_["ed25519-key-1"] = public_key_;
        }
    }

    /**
     * @brief Issues a signed Ed25519 JWS token using the current active key pair.
     *
     * Automatically populates `kid` in the header along with `iss`, `sub`, `aud`,
     * `jti`, `iat`, `nbf`, `exp`, `role`, and `scopes` in the payload.
     *
     * @param subject Token subject (`sub` claim).
     * @param role User role (`role` custom claim).
     * @param scopes Set of permission scopes (`scopes` array claim).
     * @param ttl Time-to-live duration before token expiration (defaults to 10 minutes).
     * @return Compact serialized JWS string (`header.payload.signature`).
     */
    std::string issue(const std::string& subject,
                      const std::string& role,
                      const std::set<std::string>& scopes = {"read", "write"},
                      std::chrono::seconds ttl = std::chrono::minutes{10}) const {
        const auto now = std::chrono::system_clock::now();

        return jwt::create()
            .set_type("JWS")
            .set_key_id(key_id_)
            .set_issuer(issuer_)
            .set_subject(subject)
            .set_audience(audience_)
            .set_id(generate_jti())
            .set_issued_at(now)
            .set_not_before(now)
            .set_expires_at(now + ttl)
            .set_payload_claim("role", jwt::claim(role))
            .set_payload_claim("scopes", jwt::claim(scopes))
            .sign(jwt::algorithm::ed25519{public_key_, private_key_});
    }

    /**
     * @brief Issues a signed Ed25519 JWS token using default subject, role, and scopes.
     *
     * @param ttl Time-to-live duration before token expiration (defaults to 10 minutes).
     * @return Compact serialized JWS string (`header.payload.signature`).
     */
    std::string issue(std::chrono::seconds ttl = std::chrono::minutes{10}) const {
        return issue(default_subject_, default_role_, {"read", "write"}, ttl);
    }

    /**
     * @brief Decodes and verifies a JWS token's `kid`, Ed25519 signature, timestamps, issuer, audience, and role.
     *
     * Extracts the `kid` header claim and resolves the matching public key from the active
     * (`JWS_KEY_ID`) or optional previous (`PREVIOUS_KEY_ID`) key set. If `JWS_KEY_ID` was not
     * explicitly configured in the environment, falls back to the default `PUBLIC_KEY_PATH`
     * when `kid` is not found in the map so claim validation can still proceed.
     *
     * @param token Compact serialized JWS string (`header.payload.signature`) to verify.
     * @param expected_role Expected value of the `role` payload claim.
     * @return Decoded JWT object containing verified header and payload claims.
     * @throws jwt::error::signature_verification_exception If `kid` is missing/unrecognized (when explicit) or signature verification fails.
     * @throws jwt::error::token_verification_exception If `iss`, `aud`, `role`, `nbf`, or `exp` claims fail validation.
     * @throws std::runtime_error If the token structure, Base64URL encoding, or JSON payload is malformed.
     */
    auto verify(const std::string& token, const std::string& expected_role) const {
        auto decoded = jwt::decode(token);

        if (!decoded.has_key_id()) {
            throw jwt::error::signature_verification_exception(
                jwt::error::signature_verification_error::invalid_signature
            );
        }

        const std::string token_kid = decoded.get_key_id();
        const auto key_it = public_keys_.find(token_kid);
        if (key_it == public_keys_.end() && has_explicit_kid_) {
            throw jwt::error::signature_verification_exception(
                jwt::error::signature_verification_error::invalid_signature
            );
        }

        const std::string& verification_key =
            (key_it != public_keys_.end()) ? key_it->second : public_key_;

        auto verifier = jwt::verify()
            .with_issuer(issuer_)
            .with_audience(audience_)
            .with_claim("role", jwt::claim(expected_role))
            .leeway(10)
            .allow_algorithm(jwt::algorithm::ed25519{verification_key});

        verifier.verify(decoded);
        return decoded;
    }

    /**
     * @brief Decodes and verifies a JWS token using the configured default role (`JWS_ROLE`).
     *
     * @param token Compact serialized JWS string (`header.payload.signature`) to verify.
     * @return Decoded JWT object containing verified header and payload claims.
     * @throws jwt::error::signature_verification_exception If `kid` is missing/unrecognized (when explicit) or signature verification fails.
     * @throws jwt::error::token_verification_exception If `iss`, `aud`, `role`, `nbf`, or `exp` claims fail validation.
     * @throws std::runtime_error If the token structure, Base64URL encoding, or JSON payload is malformed.
     */
    auto verify(const std::string& token) const {
        return verify(token, default_role_);
    }

private:
    std::string issuer_;
    std::string audience_;
    std::string key_id_;
    bool has_explicit_kid_;
    std::string default_subject_;
    std::string default_role_;
    std::string private_key_;
    std::string public_key_;
    std::unordered_map<std::string, std::string> public_keys_;

    /**
     * @brief Reads the entire contents of a PEM key file from disk.
     *
     * @param path Filesystem path to the PEM file.
     * @return File contents as a string.
     * @throws std::runtime_error If the file cannot be opened.
     */
    std::string read_pem_file(const std::string& path) const {
        std::ifstream file(path);
        if (!file.is_open()) {
            throw std::runtime_error("Failed to open key file: " + path);
        }
        std::stringstream buffer;
        buffer << file.rdbuf();
        return buffer.str();
    }

    /**
     * @brief Generates a unique 32-character random hex identifier for the `jti` claim.
     *
     * @return 32-character zero-padded hexadecimal token ID.
     */
    std::string generate_jti() const {
        std::random_device rd;
        std::mt19937_64 gen(rd());
        std::uniform_int_distribution<uint64_t> dist;

        std::ostringstream oss;
        oss << std::hex << std::setfill('0')
            << std::setw(16) << dist(gen)
            << std::setw(16) << dist(gen);
        return oss.str();
    }
};
