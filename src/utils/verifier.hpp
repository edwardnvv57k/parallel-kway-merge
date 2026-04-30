#pragma once
#include <vector>
#include <iostream>
#include <string>

inline bool verify(const std::vector<int>& result, const std::vector<int>& expected,
                   const std::string& name = std::string("result")) {
    if (result.size() != expected.size()) {
        std::cerr << name << " size mismatch\n";
        return false;
    }
    if (result != expected) {
        for (size_t i = 0; i < result.size(); ++i) {
            if (result[i] != expected[i]) {
                std::cerr << name << " mismatch at " << i << ": "
                          << result[i] << " vs " << expected[i] << "\n";
                return false;
            }
        }
    }
    return true;
}