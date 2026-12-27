#pragma once

#include <cstddef>
#include <cstdint>

struct ListNode {
    std::int32_t value;
    ListNode* next;
    ListNode* previous;
};

class List {
public:
    List();
    explicit List(const char* file_name);
    ~List();

    void add(int value);
    void remove(ListNode* element);
    int size() const;
    ListNode* head() const;
    void deduplicate();
    void serialize(const char* file_name) const;

private:
    ListNode* head_;
    ListNode* tail_;
    int size_;
    void clear();
};
