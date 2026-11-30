#pragma once

#include <concepts>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <string_view>

namespace test_colors {
    inline constexpr std::string_view green = "\033[1;32m";
    inline constexpr std::string_view red   = "\033[1;31m";
    inline constexpr std::string_view reset = "\033[0m";
}

inline void print_pass(std::string_view label) {
    std::cout << test_colors::green << "[PASS]";
    std::cout << test_colors::reset;
    std::cout << ' ' << label << '\n';
}

inline void print_fail(std::string_view label, std::string_view reason) {
    std::cerr << test_colors::red << "[FAIL]";
    std::cerr << test_colors::reset;
    std::cerr << ' ' << label << ' ' << reason << '\n';
}

template <typename ExceptionType, typename Func>
void assert_throws(Func&& fn, std::string_view label) {
    try {
        fn();
    } catch (const ExceptionType&) {
        print_pass(label);
        return;
    } catch (...) {
        if constexpr (!std::same_as<ExceptionType, std::exception>) {
            try {
                throw;
            } catch (const std::exception& e) {
                print_fail(label, std::string("threw unexpected exception: ") + e.what());
                std::abort();
            } catch (...) {
                // Fall through to non-std exception message
            }
        }
        print_fail(label, "threw unexpected non-std exception");
        std::abort();
    }

    print_fail(label, "did not throw");
    std::abort();
}
