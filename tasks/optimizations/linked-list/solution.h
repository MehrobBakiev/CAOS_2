#pragma once

#include <cstddef>

struct Node {
    Node * next;
    int data;
};

class LinkedList {
private:
    Node* head_ = nullptr;
    Node* a = nullptr;
    size_t p = 0;

public:
    LinkedList(size_t max_size) {
        a = new Node[max_size];
    };

    ~LinkedList() {
        delete[] a;
    }

    void push_front(int value) {
        Node* node = Node{head_, value};
        head_ = node;
    }

    const Node * head() const {
        return head_;
    }
};
