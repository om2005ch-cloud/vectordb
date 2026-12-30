#include <iostream>
#include <string>
#include <vector>
#include "keyword_index.hpp"

int main() {
    std::vector<std::string> docs = {"Swiggy food order", "Uber ride to airport",
                                     "Electricity bill payment", "Zomato dinner order"};
    KeywordIndex index;
    for (const auto& d : docs) index.add(d);

    for (std::string query : {"food order", "meal"}) {
        std::cout << "search: " << query << '\n';
        auto results = index.search(query, 3);
        if (results.empty()) std::cout << "  nothing found\n";
        for (const auto& [score, id] : results) std::cout << "  " << docs[id] << '\n';
    }
}
