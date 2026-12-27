#include "list.h"
#include <exception>
#include <iostream>
#include <string>

int main(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "Usage: list_builder <output-file> <integer> [integer ...]\n";
        return 1;
    }

    try {
        List list;
        for (int i = 2; i < argc; ++i) list.add(std::stoi(argv[i]));
        list.serialize(argv[1]);
        std::cout << "Saved " << list.size() << " numbers to " << argv[1] << '\n';
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
