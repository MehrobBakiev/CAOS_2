#pragma once

#include <cstddef>

struct Node {
    Node * next;
    int data;
};

class LinkedList {
private:
    Node* head_ = nullptr;

public:
    LinkedList(size_t max_size) {};

    ~LinkedList() {
        while (head_) {
            Node* node = head_;
            head_ = head_->next;
            delete node;
        }
    }

    void push_front(int value) {
        Node* node = new Node{head_, value};
        head_ = node;
    }

    const Node * head() const {
        return head_;
    }
};
