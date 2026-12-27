#include "index.h"

#include <algorithm>
#include <fstream>
#include <stdexcept>
#include <unordered_set>

Index::Index(const List* list) : root_(nullptr) {
    if (list == nullptr) return;
    for (ListNode* item = list->head(); item != nullptr; item = item->next) add(item);
    rebalance();
}

Index::Index(const char* file_name, const List* list) : root_(nullptr) {
    std::ifstream file(file_name, std::ios::binary);
    if (!file) throw std::runtime_error("Cannot open index file.");

    std::uint64_t count = 0;
    file.read(reinterpret_cast<char*>(&count), sizeof(count));
    if (!file) throw std::runtime_error("Index file header is incomplete.");

    std::unordered_set<int> values_in_list;
    if (list != nullptr) {
        for (ListNode* item = list->head(); item != nullptr; item = item->next) {
            values_in_list.insert(item->value);
        }
    }

    for (std::uint64_t i = 0; i < count; ++i) {
        std::int32_t value = 0;
        file.read(reinterpret_cast<char*>(&value), sizeof(value));
        if (!file) throw std::runtime_error("Index file data is incomplete.");
        if (list == nullptr || values_in_list.contains(value)) add_value(value);
    }
    rebalance();
}

Index::~Index() {
    clear(root_);
}

void Index::clear(Node* node) {
    if (node == nullptr) return;
    clear(node->left);
    clear(node->right);
    delete node;
}

bool Index::add_value(int value) {
    if (root_ == nullptr) {
        root_ = new Node{value, nullptr, nullptr};
        return true;
    }

    Node* current = root_;
    while (true) {
        if (value == current->value) return false;
        if (value < current->value) {
            if (current->left == nullptr) {
                current->left = new Node{value, nullptr, nullptr};
                return true;
            }
            current = current->left;
        } else {
            if (current->right == nullptr) {
                current->right = new Node{value, nullptr, nullptr};
                return true;
            }
            current = current->right;
        }
    }
}

void Index::add(const ListNode* element) {
    if (element != nullptr) add_value(element->value);
}

SearchResult* Index::search(int value) const {
    SearchResult* result = new SearchResult{false, 0, false, 0, false, 0};
    Node* current = root_;

    while (current != nullptr) {
        if (value == current->value) {
            result->exact = true;
            result->value = current->value;
            return result;
        }
        if (value < current->value) {
            result->has_larger = true;
            result->larger = current->value;
            current = current->left;
        } else {
            result->has_smaller = true;
            result->smaller = current->value;
            current = current->right;
        }
    }
    return result;
}

void Index::collect_values(Node* node, std::vector<int>& values) const {
    if (node == nullptr) return;
    collect_values(node->left, values);
    values.push_back(node->value);
    collect_values(node->right, values);
}

Index::Node* Index::make_balanced(const std::vector<int>& values, std::size_t begin, std::size_t end) {
    if (begin >= end) return nullptr;
    const std::size_t middle = begin + (end - begin) / 2;
    Node* node = new Node{values[middle], nullptr, nullptr};
    node->left = make_balanced(values, begin, middle);
    node->right = make_balanced(values, middle + 1, end);
    return node;
}

void Index::rebalance() {
    std::vector<int> values;
    collect_values(root_, values);
    clear(root_);
    root_ = make_balanced(values, 0, values.size());
}

void Index::serialize(const char* file_name) const {
    std::ofstream file(file_name, std::ios::binary);
    if (!file) throw std::runtime_error("Cannot create index file.");

    std::vector<int> values;
    collect_values(root_, values);
    const std::uint64_t count = static_cast<std::uint64_t>(values.size());
    file.write(reinterpret_cast<const char*>(&count), sizeof(count));
    for (int value : values) {
        const std::int32_t stored_value = value;
        file.write(reinterpret_cast<const char*>(&stored_value), sizeof(stored_value));
    }
    if (!file) throw std::runtime_error("Could not write index file.");
}
