#ifndef STACK_H
#define STACK_H

#include <memory_resource>
#include <cstddef>
#include <utility>
// #include <iterator>

template <typename T>
class Stack {
private:
    struct Node {
        T value;
        Node* next;
    };

    std::pmr::polymorphic_allocator<Node> allocator;
    Node* head{nullptr};
    size_t size{0};

public:
    class Iterator {
    public:
        using reference = T&;
        using pointer = T*;
        // using iterator_category = std::forward_iterator_tag;
        // using value_type = T;
        // using difference_type = std::ptrdiff_t;

        Iterator(Node* ptr) : current(ptr) {}

        reference operator*() const {
            return current->value;
        }

        pointer operator->() const {
            return &(current->value);
        }

        Iterator& operator++() {
            if (current) current = current->next;
            return *this;
        }

        Iterator operator++(int) {
            Iterator tmp = *this;
            ++(*this);
            return tmp;
        }

        bool operator==(const Iterator& other) const {
            return current == other.current;
        }
        
        bool operator!=(const Iterator& other) const {
            return !(*this == other);
        }

    private:
        Node* current;
    };

    explicit Stack(std::pmr::memory_resource* mr = std::pmr::get_default_resource())
        : allocator(mr) {}

    ~Stack() {
        clear();
    }

    Stack(const Stack&) = delete;
    Stack& operator=(const Stack&) = delete;

    void push(const T& value) {
        Node* newNode = allocator.allocate(1);
        allocator.construct(newNode, Node{value, head});
        head = newNode;
        ++size;
    }

    void push(T&& value) {
        Node* newNode = allocator.allocate(1);
        allocator.construct(newNode, Node{std::move(value), head});
        head = newNode;
        ++size;
    }

    template <typename... Args>
    void emplace(Args&&... args) {
        Node* newNode = allocator.allocate(1);
        allocator.construct(newNode, Node{T(std::forward<Args>(args)...), head});
        head = newNode;
        ++size;
    }

    void pop() {
        if (!head) return;

        Node* oldHead = head;
        head = head->next;

        allocator.destroy(oldHead);
        allocator.deallocate(oldHead, 1);

        --size;
    }

    T& top() {
        return head->value;
    }

    const T& top() const {
        return head->value;
    }

    bool empty() const {
        return head == nullptr;
    }

    size_t getSize() const {
        return size;
    }

    void clear() {
        while (!empty()) pop();
    }

    Iterator begin() {
        return Iterator(head);
    }

    Iterator end() {
        return Iterator(nullptr);
    }

    Iterator begin() const {
        return Iterator(head);
    }

    Iterator end() const {
        return Iterator(nullptr);
    }
};

#endif
