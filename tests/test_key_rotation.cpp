#include "EnvReader.hpp"
#include "JWSService.hpp"
#include "test_helpers.hpp"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;

namespace {

struct TempDirGuard {
    fs::path dir;
    explicit TempDirGuard(fs::path p) : dir(std::move(p)) {
        fs::remove_all(dir);
        fs::create_directories(dir);
    }
    ~TempDirGuard() {
        std::error_code ec;
        fs::remove_all(dir, ec);
    }
};

// Helper for creating keypairs
std::string resolve_openssl_bin() {
    if (fs::exists("/opt/homebrew/opt/openssl@3/bin/openssl")) {
        return "/opt/homebrew/opt/openssl@3/bin/openssl";
    }
    if (fs::exists("/usr/local/opt/openssl@3/bin/openssl")) {
        return "/usr/local/opt/openssl@3/bin/openssl";
    }
    return "openssl";
}

void generate_ed25519_pair(const fs::path& priv_path, const fs::path& pub_path) {
    const std::string openssl_bin = resolve_openssl_bin();
    const std::string cmd_priv =
        "\"" + openssl_bin + "\" genpkey -algorithm Ed25519 -out \"" + priv_path.string() + "\" 2>/dev/null";
    const std::string cmd_pub =
        "\"" + openssl_bin + "\" pkey -in \"" + priv_path.string() + "\" -pubout -out \"" + pub_path.string() + "\" 2>/dev/null";

    if (std::system(cmd_priv.c_str()) != 0 || std::system(cmd_pub.c_str()) != 0) {
        throw std::runtime_error("Failed to generate temporary Ed25519 key pair via openssl");
    }
}

void write_env_file(const fs::path& env_path,
                    const std::string& active_kid,
                    const fs::path& active_priv,
                    const fs::path& active_pub,
                    const std::string& prev_kid = "",
                    const fs::path& prev_pub = {}) {
    std::ofstream out(env_path);
    if (!out.is_open()) {
        throw std::runtime_error("Failed to create temp .env file: " + env_path.string());
    }

    out << "JWS_ISSUER=jws-rotation-test\n"
        << "JWS_AUDIENCE=jws-client-api\n"
        << "JWS_SUBJECT=demo-user\n"
        << "JWS_ROLE=admin\n"
        << "JWS_KEY_ID=" << active_kid << "\n"
        << "PRIVATE_KEY_PATH=" << active_priv.string() << "\n"
        << "PUBLIC_KEY_PATH=" << active_pub.string() << "\n";

    if (!prev_kid.empty() && !prev_pub.empty()) {
        out << "PREVIOUS_KEY_ID=" << prev_kid << "\n"
            << "PREVIOUS_PUBLIC_KEY_PATH=" << prev_pub.string() << "\n";
    }
}

} // namespace

int main() {
    try {
        TempDirGuard tmp(fs::temp_directory_path() / "jws_key_rotation_test");

        const fs::path key1_priv = tmp.dir / "key1.priv.pem";
        const fs::path key1_pub  = tmp.dir / "key1.pub.pem";
        const fs::path key2_priv = tmp.dir / "key2.priv.pem";
        const fs::path key2_pub  = tmp.dir / "key2.pub.pem";
        const fs::path key3_priv = tmp.dir / "key3.priv.pem";
        const fs::path key3_pub  = tmp.dir / "key3.pub.pem";

        generate_ed25519_pair(key1_priv, key1_pub);
        generate_ed25519_pair(key2_priv, key2_pub);
        generate_ed25519_pair(key3_priv, key3_pub);

        // Phase 1: Issue token before rotation using key-1
        const fs::path env_before = tmp.dir / "before.env";
        write_env_file(env_before, "ed25519-key-1", key1_priv, key1_pub);

        JWSService service_before{EnvReader{env_before.string()}};
        const std::string token_from_key1 = service_before.issue("alice", "admin");
        service_before.verify(token_from_key1, "admin");
        print_pass("Pre-rotation token issued and verified with key-1");

        // Phase 2: Rotate active key to key-2 while keeping key-1 as PREVIOUS_KEY_ID
        const fs::path env_rotated = tmp.dir / "rotated.env";
        write_env_file(env_rotated, "ed25519-key-2", key2_priv, key2_pub, "ed25519-key-1", key1_pub);

        JWSService service_rotated{EnvReader{env_rotated.string()}};

        // Old token signed with key-1 must still verify during overlap window
        const auto verified_old = service_rotated.verify(token_from_key1, "admin");
        if (verified_old.get_key_id() != "ed25519-key-1") {
            print_fail("Overlap verification", "unexpected kid on old token");
            return 1;
        }
        print_pass("Old token signed with key-1 still verified after rotation");

        // New token signed with key-2 must verify and use new active kid
        const std::string token_from_key2 = service_rotated.issue("bob", "admin");
        const auto verified_new = service_rotated.verify(token_from_key2, "admin");
        if (verified_new.get_key_id() != "ed25519-key-2") {
            print_fail("New key issuance", "expected kid ed25519-key-2");
            return 1;
        }
        print_pass("New token issued and verified with rotated key-2");

        // Phase 3: Token signed by an unknown / unconfigured key must be rejected
        const fs::path env_unknown = tmp.dir / "unknown.env";
        write_env_file(env_unknown, "ed25519-key-unknown", key3_priv, key3_pub);

        JWSService service_unknown{EnvReader{env_unknown.string()}};
        const std::string token_from_unknown = service_unknown.issue("mallory", "admin");

        assert_throws<jwt::error::signature_verification_exception>(
            [&]() { service_rotated.verify(token_from_unknown, "admin"); },
            "Token from unknown/retired key rejected"
        );

        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Test setup error: " << e.what() << '\n';
        return 1;
    }
}
