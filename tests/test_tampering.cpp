#include "JWSService.hpp"
#include "test_helpers.hpp"

#include <cstddef>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

int main() {
    try {
        JWSService jws;

        // 1. Corrupted payload bytes (throws std::runtime_error or signature_verification_exception)
        {
            std::string token = jws.issue("test-user", "admin");
            const auto first_dot  = token.find('.');
            const auto second_dot = token.find('.', first_dot + 1);

            const std::size_t mid = first_dot + 1 + (second_dot - first_dot - 1) / 2;
            token[mid] = (token[mid] == 'A') ? 'B' : 'A';

            assert_throws<std::exception>(
                [&]() { jws.verify(token, "admin"); },
                "Corrupted payload bytes rejected"
            );
        }

        // 2. Forged valid-JSON payload swap (specifically triggers signature_verification_exception)
        {
            const std::string original = jws.issue("test-user", "user");
            const std::string forged   = jws.issue("test-user", "admin");

            const auto orig_first_dot  = original.find('.');
            const auto orig_second_dot = original.find('.', orig_first_dot + 1);

            const auto forged_first_dot  = forged.find('.');
            const auto forged_second_dot = forged.find('.', forged_first_dot + 1);

            const std::string tampered_token =
                original.substr(0, orig_first_dot + 1) +
                forged.substr(forged_first_dot + 1, forged_second_dot - forged_first_dot - 1) +
                original.substr(orig_second_dot);

            assert_throws<jwt::error::signature_verification_exception>(
                [&]() { jws.verify(tampered_token, "admin"); },
                "Forged payload signature rejected"
            );
        }

        // 3. Tampered signature segment
        {
            std::string token = jws.issue("test-user", "admin");
            const auto last_dot = token.rfind('.');
            const std::size_t sig_mid = last_dot + 1 + (token.size() - last_dot - 1) / 2;
            token[sig_mid] = (token[sig_mid] == 'A') ? 'B' : 'A';

            assert_throws<jwt::error::signature_verification_exception>(
                [&]() { jws.verify(token, "admin"); },
                "Tampered signature rejected"
            );
        }

        // 4. Malformed token string
        {
            assert_throws<std::runtime_error>(
                [&]() { jws.verify("not.a.valid.jwt.token", "admin"); },
                "Malformed token rejected"
            );
        }

        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Test setup error: " << e.what() << '\n';
        return 1;
    }
}
