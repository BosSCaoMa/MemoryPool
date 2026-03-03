#pragma once

#include <cstddef>

namespace aurora {

struct BlockBatch {
    void* head{nullptr};
    void* tail{nullptr};
    std::size_t count{0};
};

class FreeList {
public:
    void Push(void* block);
    void* Pop();
    void PushRange(void* head, void* tail, std::size_t count);
    BlockBatch PopRange(std::size_t count);
    std::size_t Size() const;
    bool Empty() const;

private:
    struct Node;
    static Node* ToNode(void* block);
    static void* ToVoid(Node* node);
    static Node*& Next(Node* node);

    Node* head_{nullptr};
    std::size_t size_{0};
};

}  // namespace aurora
