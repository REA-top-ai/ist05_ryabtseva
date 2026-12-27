#include "list.h"

#include <fstream>
#include <stdexcept>
#include <unordered_set>

List::List() : head_(nullptr), tail_(nullptr), size_(0) {}

List::List(const char* file_name) : List() {
    std::ifstream file(file_name, std::ios::binary);
    if (!file) throw std::runtime_error("Cannot open list file.");

    std::uint64_t count = 0;
    file.read(reinterpret_cast<char*>(&count), sizeof(count));
    if (!file) throw std::runtime_error("List file header is incomplete.");

    for (std::uint64_t i = 0; i < count; ++i) {
        std::int32_t value = 0;
        file.read(reinterpret_cast<char*>(&value), sizeof(value));
        if (!file) throw std::runtime_error("List file data is incomplete.");
        add(value);
    }
}

List::~List() {
    clear();
}

void List::clear() {
    ListNode* current = head_;
    while (current != nullptr) {
        ListNode* next = current->next;
        delete current;
        current = next;
    }
    head_ = nullptr;
    tail_ = nullptr;
    size_ = 0;
}

void List::add(int value) {
    ListNode* node = new ListNode{value, nullptr, tail_};
    if (tail_ == nullptr) {
        head_ = node;
    } else {
        tail_->next = node;
    }
    tail_ = node;
    ++size_;
}

void List::remove(ListNode* element) {
    if (element == nullptr) return;

    if (element->previous != nullptr) element->previous->next = element->next;
    else head_ = element->next;

    if (element->next != nullptr) element->next->previous = element->previous;
    else tail_ = element->previous;

    delete element;
    --size_;
}

int List::size() const {
    return size_;
}

ListNode* List::head() const {
    return head_;
}

void List::deduplicate() {
    std::unordered_set<int> found;
    ListNode* current = head_;
    while (current != nullptr) {
        ListNode* next = current->next;
        if (found.contains(current->value)) remove(current);
        else found.insert(current->value);
        current = next;
    }
}

void List::serialize(const char* file_name) const {
    std::ofstream file(file_name, std::ios::binary);
    if (!file) throw std::runtime_error("Cannot create list file.");

    const std::uint64_t count = static_cast<std::uint64_t>(size_);
    file.write(reinterpret_cast<const char*>(&count), sizeof(count));
    for (ListNode* current = head_; current != nullptr; current = current->next) {
        const std::int32_t value = current->value;
        file.write(reinterpret_cast<const char*>(&value), sizeof(value));
    }
    if (!file) throw std::runtime_error("Could not write list file.");
}
