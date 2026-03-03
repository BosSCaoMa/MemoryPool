#include "aurora/FreeList.h"

#include <cassert>

namespace aurora {

struct FreeList::Node {
    Node* next;
};

FreeList::Node* FreeList::ToNode(void* block) {
    return reinterpret_cast<Node*>(block);
}

void* FreeList::ToVoid(Node* node) {
    return reinterpret_cast<void*>(node);
}

FreeList::Node*& FreeList::Next(Node* node) {
    return node->next;
}

void FreeList::Push(void* block) {
    if (block == nullptr) {
        return;
    }
    Node* node = ToNode(block);
    Next(node) = head_;
    head_ = node;
    ++size_;
}

void* FreeList::Pop() {
    if (head_ == nullptr) {
        return nullptr;
    }
    Node* node = head_;
    head_ = Next(node);
    --size_;
    return ToVoid(node);
}

void FreeList::PushRange(void* head, void* tail, std::size_t count) {
    if (head == nullptr || tail == nullptr || count == 0) {
        return;
    }
    Node* batchHead = ToNode(head);
    Node* batchTail = ToNode(tail);
    Next(batchTail) = head_;
    head_ = batchHead;
    size_ += count;
}

BlockBatch FreeList::PopRange(std::size_t count) {
    BlockBatch batch;
    if (count == 0 || head_ == nullptr) {
        return batch;
    }

    Node* rangeHead = head_;
    Node* current = head_;
    std::size_t taken = 1;

    while (taken < count && Next(current) != nullptr) {
        current = Next(current);
        ++taken;
    }

    Node* next = Next(current);
    Next(current) = nullptr;
    head_ = next;
    size_ -= taken;

    batch.head = ToVoid(rangeHead);
    batch.tail = ToVoid(current);
    batch.count = taken;
    return batch;
}

std::size_t FreeList::Size() const {
    return size_;
}

bool FreeList::Empty() const {
    return size_ == 0;
}

}  // namespace aurora
