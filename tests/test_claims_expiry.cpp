#include "EnvReader.hpp"
#include "JWSService.hpp"
#include "test_helpers.hpp"

#include <chrono>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>

int main() {
    try {
        JWSService jws;

        // 1. Role mismatch
        {
            const std::string token = jws.issue("test-user", "guest");

            assert_throws<jwt::error::token_verification_exception>(
                [&]() { jws.verify(token, "admin"); },
                "Mismatched role rejected"
            );
        }

        // 2. Expired token (older than 10s leeway)
        {
            const std::string expired_token = jws.issue("test-user", "admin", {"read"}, std::chrono::seconds{-30});

            assert_throws<jwt::error::token_verification_exception>(
                [&]() { jws.verify(expired_token, "admin"); },
                "Expired token rejected"
            );
        }

        // 3. Audience mismatch
        {
            const std::string temp_env = ".env.test_aud";
            {
                std::ofstream out(temp_env);
                out << "JWS_AUDIENCE=other-service-api\n";
            }

            JWSService other_aud_service{EnvReader{temp_env}};
            std::remove(temp_env.c_str());

            const std::string wrong_aud_token = other_aud_service.issue("test-user", "admin");

            assert_throws<jwt::error::token_verification_exception>(
                [&]() { jws.verify(wrong_aud_token, "admin"); },
                "Mismatched audience rejected"
            );
        }

        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Test setup error: " << e.what() << '\n';
        return 1;
    }
}
