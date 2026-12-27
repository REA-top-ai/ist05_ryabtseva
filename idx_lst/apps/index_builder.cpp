#include "index.h"
#include "list.h"
#include <exception>
#include <iostream>

int main(int argc, char** argv) {
    if (argc != 3) {
        std::cerr << "Usage: index_builder <list-file> <index-file>\n";
        return 1;
    }

    try {
        List list(argv[1]);
        Index index(&list);
        index.serialize(argv[2]);
        std::cout << "Index saved to " << argv[2] << '\n';
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
