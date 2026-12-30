#include <iomanip>
#include <iostream>
#include <string>
#include <vector>
#include "flat_index.hpp"

int main() {
    // made-up numbers: {food, travel, bills}
    std::vector<std::string> names = {"Swiggy order", "Uber ride", "Electricity bill"};

    FlatIndex index(3);
    index.add(0, {1.0f, 0.0f, 0.1f});
    index.add(1, {0.1f, 1.0f, 0.0f});
    index.add(2, {0.0f, 0.1f, 1.0f});

    // our search: something about food
    for (const auto& r : index.search({0.9f, 0.1f, 0.0f}, 3)) {
        std::cout << names[r.id] << "  "
                  << std::fixed << std::setprecision(2) << r.score << '\n';
    }
}
