#pragma once

#include "list.h"
#include <cstdint>
#include <vector>

struct SearchResult {
    bool exact;
    int value;
    bool has_smaller;
    int smaller;
    bool has_larger;
    int larger;
};

class Index {
public:
    explicit Index(const List* list);
    Index(const char* file_name, const List* list);
    ~Index();

    void add(const ListNode* element);
    SearchResult* search(int value) const;
    void rebalance();
    void serialize(const char* file_name) const;

private:
    struct Node {
        int value;
        Node* left;
        Node* right;
    };

    Node* root_;
    bool add_value(int value);
    void clear(Node* node);
    void collect_values(Node* node, std::vector<int>& values) const;
    Node* make_balanced(const std::vector<int>& values, std::size_t begin, std::size_t end);
};
