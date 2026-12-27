#include "list.h"
#include <exception>
#include <iostream>

int main(int argc, char** argv) {
    if (argc != 3) {
        std::cerr << "Usage: deduplicate_list <input-file> <output-file>\n";
        return 1;
    }

    try {
        List list(argv[1]);
        const int before = list.size();
        list.deduplicate();
        list.serialize(argv[2]);
        std::cout << "Removed " << before - list.size() << " duplicates.\n"
                  << "Saved " << list.size() << " numbers to " << argv[2] << '\n';
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
