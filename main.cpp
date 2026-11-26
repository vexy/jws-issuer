#include <jwt-cpp/jwt.h>
#include <iostream>
#include <exception>

int main() {
    const std::string issuer = "vexy";           //TODO: Move to .env
    const std::string secret = "some_secret";    //TODO: Move to .env

    try {
        // Create token
        std::string token = jwt::create()
            .set_issuer(issuer)
            .set_type("JWS")
            .set_payload_claim("sample", jwt::claim(std::string("test")))
            .sign(jwt::algorithm::hs256{secret});

        std::cout << "Generated Token:\n" << token << "\n\n";

        // Decode the token
        auto decoded = jwt::decode(token);
        std::cout << "Decoded Header:  " << decoded.get_header() << "\n";
        std::cout << "Decoded Payload: " << decoded.get_payload() << "\n";

        // Verify the signature
        auto verifier = jwt::verify()
            .with_issuer(issuer)
            .allow_algorithm(jwt::algorithm::hs256{secret});

        verifier.verify(decoded);
        std::cout << "Signature verified successfully!\n";

    } catch (const std::exception& e) {
        std::cerr << "JWT Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
