#ifndef SJTU_LIST_HPP
#define SJTU_LIST_HPP
#include "exceptions.hpp"
#include "algorithm.hpp"
#include <climits>
#include <cstddef>

namespace sjtu {
template<typename T> class list {
protected:
    class node {
    public:
        node *prev, *next;
        list *owner;
        bool sentinel;
        node(list *o, bool s) : prev(this), next(this), owner(o), sentinel(s) {}
    };
    class value_node : public node {
    public:
        T value;
        value_node(list *o, const T &v) : node(o, false), value(v) {}
    };
    node head;
    size_t count;
    static T &value(node *p) { return static_cast<value_node *>(p)->value; }
    node *insert(node *pos, node *cur) {
        cur->prev = pos->prev; cur->next = pos;
        pos->prev->next = cur; pos->prev = cur;
        return cur;
    }
    node *erase(node *pos) {
        pos->prev->next = pos->next; pos->next->prev = pos->prev;
        return pos;
    }
public:
    class const_iterator;
    class iterator {
        friend class list;
        friend class const_iterator;
        node *ptr;
        explicit iterator(node *p) : ptr(p) {}
    public:
        iterator() : ptr(nullptr) {}
        iterator operator++(int) { iterator old = *this; ++*this; return old; }
        iterator &operator++() {
            if (!ptr || ptr->sentinel) throw invalid_iterator();
            ptr = ptr->next; return *this;
        }
        iterator operator--(int) { iterator old = *this; --*this; return old; }
        iterator &operator--() {
            if (!ptr || ptr->prev->sentinel) throw invalid_iterator();
            ptr = ptr->prev; return *this;
        }
        T &operator*() const {
            if (!ptr || ptr->sentinel) throw invalid_iterator();
            return value(ptr);
        }
        T *operator->() const { return &operator*(); }
        bool operator==(const iterator &rhs) const { return ptr == rhs.ptr; }
        bool operator==(const const_iterator &rhs) const { return ptr == rhs.ptr; }
        bool operator!=(const iterator &rhs) const { return !(*this == rhs); }
        bool operator!=(const const_iterator &rhs) const { return !(*this == rhs); }
    };
    class const_iterator {
        friend class list;
        friend class iterator;
        node *ptr;
        explicit const_iterator(node *p) : ptr(p) {}
    public:
        const_iterator() : ptr(nullptr) {}
        const_iterator(const iterator &it) : ptr(it.ptr) {}
        const_iterator operator++(int) { const_iterator old = *this; ++*this; return old; }
        const_iterator &operator++() {
            if (!ptr || ptr->sentinel) throw invalid_iterator();
            ptr = ptr->next; return *this;
        }
        const_iterator operator--(int) { const_iterator old = *this; --*this; return old; }
        const_iterator &operator--() {
            if (!ptr || ptr->prev->sentinel) throw invalid_iterator();
            ptr = ptr->prev; return *this;
        }
        const T &operator*() const {
            if (!ptr || ptr->sentinel) throw invalid_iterator();
            return value(ptr);
        }
        const T *operator->() const { return &operator*(); }
        bool operator==(const iterator &rhs) const { return ptr == rhs.ptr; }
        bool operator==(const const_iterator &rhs) const { return ptr == rhs.ptr; }
        bool operator!=(const iterator &rhs) const { return !(*this == rhs); }
        bool operator!=(const const_iterator &rhs) const { return !(*this == rhs); }
    };
    list() : head(this, true), count(0) {}
    list(const list &other) : head(this, true), count(0) {
        try {
            for (node *p = other.head.next; p != &other.head; p = p->next) push_back(value(p));
        } catch (...) { clear(); throw; }
    }
    virtual ~list() { clear(); }
    list &operator=(const list &other) {
        if (this == &other) return *this;
        list copy(other);
        clear();
        if (!copy.empty()) {
            head.next = copy.head.next; head.prev = copy.head.prev;
            head.next->prev = head.prev->next = &head;
            count = copy.count;
            for (node *p = head.next; p != &head; p = p->next) p->owner = this;
            copy.head.next = copy.head.prev = &copy.head; copy.count = 0;
        }
        return *this;
    }
    const T &front() const {
        if (empty()) throw container_is_empty();
        return value(head.next);
    }
    const T &back() const {
        if (empty()) throw container_is_empty();
        return value(head.prev);
    }
    iterator begin() { return iterator(head.next); }
    const_iterator cbegin() const { return const_iterator(head.next); }
    iterator end() { return iterator(&head); }
    const_iterator cend() const { return const_iterator(const_cast<node *>(&head)); }
    const_iterator begin() const { return cbegin(); }
    const_iterator end() const { return cend(); }
    virtual bool empty() const { return count == 0; }
    virtual size_t size() const { return count; }
    virtual void clear() {
        node *p = head.next;
        while (p != &head) {
            node *next = p->next;
            delete static_cast<value_node *>(p); p = next;
        }
        head.next = head.prev = &head; count = 0;
    }
    virtual iterator insert(iterator pos, const T &v) {
        if (!pos.ptr || pos.ptr->owner != this) throw invalid_iterator();
        node *p = new value_node(this, v);
        insert(pos.ptr, p); ++count;
        return iterator(p);
    }
    virtual iterator erase(iterator pos) {
        if (empty()) throw container_is_empty();
        if (!pos.ptr || pos.ptr->owner != this || pos.ptr->sentinel) throw invalid_iterator();
        node *next = pos.ptr->next;
        delete static_cast<value_node *>(erase(pos.ptr)); --count;
        return iterator(next);
    }
    void push_back(const T &v) { insert(end(), v); }
    void pop_back() {
        if (empty()) throw container_is_empty();
        erase(iterator(head.prev));
    }
    void push_front(const T &v) { insert(begin(), v); }
    void pop_front() {
        if (empty()) throw container_is_empty();
        erase(begin());
    }
    void sort() {
        // Merge adjacent runs in place, preserving a valid ring if comparison throws.
        for (size_t width = 1; width < count;) {
            node *start = head.next;
            size_t remaining = count;
            while (remaining > width) {
                node *left = start, *right = start;
                for (size_t i = 0; i < width; ++i) right = right->next;
                size_t a = width;
                size_t b = remaining - width < width ? remaining - width : width;
                remaining -= a + b;
                node *after = right;
                for (size_t i = 0; i < b; ++i) after = after->next;
                while (a && b) {
                    if (value(right) < value(left)) {
                        node *next = right->next;
                        insert(left, erase(right)); right = next; --b;
                    } else { left = left->next; --a; }
                }
                start = after;
            }
            if (width > count / 2) break;
            width *= 2;
        }
    }
    void merge(list &other) {
        if (this == &other) return;
        node *p = head.next, *q = other.head.next;
        while (q != &other.head) {
            while (p != &head && !(value(q) < value(p))) p = p->next;
            node *next = q->next;
            other.erase(q); insert(p, q); q->owner = this;
            ++count; --other.count; q = next;
        }
    }
    void reverse() {
        node *p = &head;
        do {
            node *next = p->next;
            p->next = p->prev; p->prev = next; p = next;
        } while (p != &head);
    }
    void unique() {
        node *p = head.next;
        while (p != &head && p->next != &head) {
            if (value(p) == value(p->next)) erase(iterator(p->next));
            else p = p->next;
        }
    }
};
}
#endif
