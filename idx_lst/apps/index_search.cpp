#include "index.h"
#include "list.h"
#include <exception>
#include <iostream>

int main(int argc, char** argv) {
    if (argc != 4) {
        std::cerr << "Usage: index_search <list-file> <index-file> <number>\n";
        return 1;
    }

    try {
        List list(argv[1]);
        Index index(argv[2], &list);
        const int wanted = std::stoi(argv[3]);
        SearchResult* result = index.search(wanted);

        if (result->exact) {
            std::cout << "Exact match: " << result->value << '\n';
        } else {
            std::cout << "No exact match for " << wanted << ".\n";
            if (result->has_smaller) std::cout << "Nearest smaller: " << result->smaller << '\n';
            if (result->has_larger) std::cout << "Nearest larger: " << result->larger << '\n';
        }
        delete result;
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
