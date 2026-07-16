/**
 * implement a container like std::linked_hashmap
 */
#ifndef SJTU_LINKEDHASHMAP_HPP
#define SJTU_LINKEDHASHMAP_HPP

#include <functional>
#include <cstddef>
#include "utility.hpp"
#include "exceptions.hpp"

namespace sjtu {
    
template<
    class Key,
    class T,
    class Hash = std::hash<Key>, 
    class Equal = std::equal_to<Key>
> class linked_hashmap {
public:
    typedef pair<const Key, T> value_type;
    
private:
    struct ListNode {
        value_type* data_ptr;
        ListNode* prev;
        ListNode* next;
        ListNode* next_in_bucket;
        ListNode* prev_in_bucket;
        
        ListNode() : data_ptr(nullptr), prev(nullptr), next(nullptr), next_in_bucket(nullptr), prev_in_bucket(nullptr) {}
        
        ListNode(const Key& k, const T& v) : prev(nullptr), next(nullptr), next_in_bucket(nullptr), prev_in_bucket(nullptr) {
            data_ptr = new value_type(k, v);
        }
        
        ListNode(const value_type& val) : prev(nullptr), next(nullptr), next_in_bucket(nullptr), prev_in_bucket(nullptr) {
            data_ptr = new value_type(val);
        }
        
        ~ListNode() {
            if (data_ptr) {
                delete data_ptr;
            }
        }
        
    private:
        ListNode(const ListNode&);
        ListNode& operator=(const ListNode&);
    };
    
    ListNode** buckets;
    size_t bucket_count;
    size_t num_elements;
    float max_load_factor;
    
    ListNode* head_sentinel;
    ListNode* tail_sentinel;
    
    Hash hash_func;
    Equal equal_func;
    
    static constexpr size_t INIT_BUCKET_COUNT = 16;
    static constexpr float DEFAULT_LOAD_FACTOR = 0.75f;
    
    void init_buckets() {
        buckets = new ListNode*[bucket_count];
        for (size_t i = 0; i < bucket_count; ++i) {
            buckets[i] = nullptr;
        }
    }
    
    void link_node_to_list(ListNode* node) {
        node->prev = tail_sentinel->prev;
        node->next = tail_sentinel;
        tail_sentinel->prev->next = node;
        tail_sentinel->prev = node;
    }
    
    void unlink_node_from_list(ListNode* node) {
        node->prev->next = node->next;
        node->next->prev = node->prev;
    }
    
    size_t get_bucket_index(const Key& key) const {
        return hash_func(key) % bucket_count;
    }
    
    void resize_buckets(size_t new_bucket_count) {
        delete[] buckets;
        bucket_count = new_bucket_count;
        buckets = new ListNode*[bucket_count];
        for (size_t i = 0; i < bucket_count; ++i) {
            buckets[i] = nullptr;
        }
    }
    
    void rehash() {
        for (size_t i = 0; i < bucket_count; ++i) {
            buckets[i] = nullptr;
        }
        
        for (ListNode* node = head_sentinel->next; node != tail_sentinel; node = node->next) {
            size_t idx = get_bucket_index(node->data_ptr->first);
            node->next_in_bucket = buckets[idx];
            if (buckets[idx]) {
                buckets[idx]->prev_in_bucket = node;
            }
            buckets[idx] = node;
            node->prev_in_bucket = nullptr;
        }
    }
    
    void check_rehash() {
        if (num_elements >= static_cast<size_t>(bucket_count * max_load_factor)) {
            resize_buckets(bucket_count * 2);
            rehash();
        }
    }
    
    ListNode* find_node(const Key& key) const {
        size_t idx = get_bucket_index(key);
        ListNode* node = buckets[idx];
        while (node) {
            if (equal_func(node->data_ptr->first, key)) {
                return node;
            }
            node = node->next_in_bucket;
        }
        return nullptr;
    }
    
    void copy_from(const linked_hashmap& other) {
        clear();
        for (ListNode* node = other.head_sentinel->next; node != other.tail_sentinel; node = node->next) {
            insert(*node->data_ptr);
        }
    }
    
    void destroy_all() {
        ListNode* current = head_sentinel->next;
        while (current != tail_sentinel) {
            ListNode* next = current->next;
            delete current;
            current = next;
        }
    }
    
public:
    class const_iterator;
    class iterator {
    private:
        ListNode* node;
        const linked_hashmap* map;
        
    public:
        using difference_type = std::ptrdiff_t;
        using value_type = typename linked_hashmap::value_type;
        using pointer = value_type*;
        using reference = value_type&;
        using iterator_category = std::bidirectional_iterator_tag;
        
        iterator() : node(nullptr), map(nullptr) {}
        iterator(ListNode* n, const linked_hashmap* m) : node(n), map(m) {}
        iterator(const iterator& other) : node(other.node), map(other.map) {}
        
        iterator operator++(int) {
            iterator tmp = *this;
            ++(*this);
            return tmp;
        }
        
        iterator& operator++() {
            if (node == nullptr || node == map->tail_sentinel) {
                throw invalid_iterator();
            }
            node = node->next;
            return *this;
        }
        
        iterator operator--(int) {
            iterator tmp = *this;
            --(*this);
            return tmp;
        }
        
        iterator& operator--() {
            if (node == nullptr || node == map->head_sentinel) {
                throw invalid_iterator();
            }
            node = node->prev;
            return *this;
        }
        
        value_type& operator*() const {
            return *node->data_ptr;
        }
        
        bool operator==(const iterator& rhs) const {
            return node == rhs.node;
        }
        
        bool operator==(const const_iterator& rhs) const;
        
        bool operator!=(const iterator& rhs) const {
            return node != rhs.node;
        }
        
        bool operator!=(const const_iterator& rhs) const;
        
        value_type* operator->() const noexcept {
            return node->data_ptr;
        }
        
        friend class linked_hashmap;
        friend class const_iterator;
    };
    
    class const_iterator {
    private:
        const ListNode* node;
        const linked_hashmap* map;
        
    public:
        using difference_type = std::ptrdiff_t;
        using value_type = typename linked_hashmap::value_type;
        using pointer = const value_type*;
        using reference = const value_type&;
        using iterator_category = std::bidirectional_iterator_tag;
        
        const_iterator() : node(nullptr), map(nullptr) {}
        const_iterator(const ListNode* n, const linked_hashmap* m) : node(n), map(m) {}
        const_iterator(const const_iterator& other) : node(other.node), map(other.map) {}
        const_iterator(const iterator& other) : node(other.node), map(other.map) {}
        
        const_iterator operator++(int) {
            const_iterator tmp = *this;
            ++(*this);
            return tmp;
        }
        
        const_iterator& operator++() {
            if (node == nullptr || node == map->tail_sentinel) {
                throw invalid_iterator();
            }
            node = node->next;
            return *this;
        }
        
        const_iterator operator--(int) {
            const_iterator tmp = *this;
            --(*this);
            return tmp;
        }
        
        const_iterator& operator--() {
            if (node == nullptr || node == map->head_sentinel) {
                throw invalid_iterator();
            }
            node = node->prev;
            return *this;
        }
        
        const value_type& operator*() const {
            return *node->data_ptr;
        }
        
        bool operator==(const const_iterator& rhs) const {
            return node == rhs.node;
        }
        
        bool operator==(const iterator& rhs) const {
            return node == rhs.node;
        }
        
        bool operator!=(const const_iterator& rhs) const {
            return node != rhs.node;
        }
        
        bool operator!=(const iterator& rhs) const {
            return node != rhs.node;
        }
        
        const value_type* operator->() const noexcept {
            return node->data_ptr;
        }
        
        friend class linked_hashmap;
        friend class iterator;
    };

    linked_hashmap() : bucket_count(INIT_BUCKET_COUNT), num_elements(0), max_load_factor(DEFAULT_LOAD_FACTOR) {
        init_buckets();
        head_sentinel = new ListNode();
        tail_sentinel = new ListNode();
        head_sentinel->next = tail_sentinel;
        tail_sentinel->prev = head_sentinel;
    }
    
    linked_hashmap(const linked_hashmap& other) : bucket_count(INIT_BUCKET_COUNT), num_elements(0), max_load_factor(DEFAULT_LOAD_FACTOR) {
        init_buckets();
        head_sentinel = new ListNode();
        tail_sentinel = new ListNode();
        head_sentinel->next = tail_sentinel;
        tail_sentinel->prev = head_sentinel;
        copy_from(other);
    }
    
    linked_hashmap& operator=(const linked_hashmap& other) {
        if (this != &other) {
            copy_from(other);
        }
        return *this;
    }
    
    ~linked_hashmap() {
        clear();
        delete head_sentinel;
        delete tail_sentinel;
        delete[] buckets;
    }
    
    T& at(const Key& key) {
        ListNode* node = find_node(key);
        if (!node) {
            throw index_out_of_bound();
        }
        return node->data_ptr->second;
    }
    
    const T& at(const Key& key) const {
        ListNode* node = find_node(key);
        if (!node) {
            throw index_out_of_bound();
        }
        return node->data_ptr->second;
    }
    
    T& operator[](const Key& key) {
        ListNode* node = find_node(key);
        if (node) {
            return node->data_ptr->second;
        }
        check_rehash();
        size_t idx = get_bucket_index(key);
        ListNode* new_node = new ListNode(key, T());
        
        new_node->next_in_bucket = buckets[idx];
        if (buckets[idx]) {
            buckets[idx]->prev_in_bucket = new_node;
        }
        buckets[idx] = new_node;
        
        link_node_to_list(new_node);
        ++num_elements;
        return new_node->data_ptr->second;
    }
    
    const T& operator[](const Key& key) const {
        ListNode* node = find_node(key);
        if (!node) {
            throw index_out_of_bound();
        }
        return node->data_ptr->second;
    }
    
    iterator begin() {
        return iterator(head_sentinel->next, this);
    }
    
    const_iterator cbegin() const {
        return const_iterator(head_sentinel->next, this);
    }
    
    iterator end() {
        return iterator(tail_sentinel, this);
    }
    
    const_iterator cend() const {
        return const_iterator(tail_sentinel, this);
    }
    
    bool empty() const {
        return num_elements == 0;
    }
    
    size_t size() const {
        return num_elements;
    }
    
    void clear() {
        destroy_all();
        head_sentinel->next = tail_sentinel;
        tail_sentinel->prev = head_sentinel;
        
        for (size_t i = 0; i < bucket_count; ++i) {
            buckets[i] = nullptr;
        }
        num_elements = 0;
    }
    
    pair<iterator, bool> insert(const value_type& value) {
        ListNode* existing = find_node(value.first);
        if (existing) {
            return pair<iterator, bool>(iterator(existing, this), false);
        }
        
        check_rehash();
        size_t idx = get_bucket_index(value.first);
        ListNode* new_node = new ListNode(value);
        
        new_node->next_in_bucket = buckets[idx];
        if (buckets[idx]) {
            buckets[idx]->prev_in_bucket = new_node;
        }
        buckets[idx] = new_node;
        
        link_node_to_list(new_node);
        ++num_elements;
        
        return pair<iterator, bool>(iterator(new_node, this), true);
    }
    
    void erase(iterator pos) {
        if (pos.node == nullptr || pos.node == tail_sentinel || pos.map != this) {
            throw invalid_iterator();
        }
        
        ListNode* node = pos.node;
        
        if (node->prev_in_bucket) {
            node->prev_in_bucket->next_in_bucket = node->next_in_bucket;
        } else {
            size_t idx = get_bucket_index(node->data_ptr->first);
            buckets[idx] = node->next_in_bucket;
        }
        if (node->next_in_bucket) {
            node->next_in_bucket->prev_in_bucket = node->prev_in_bucket;
        }
        
        unlink_node_from_list(node);
        delete node;
        --num_elements;
    }
    
    size_t count(const Key& key) const {
        return find_node(key) ? 1 : 0;
    }
    
    iterator find(const Key& key) {
        ListNode* node = find_node(key);
        if (node) {
            return iterator(node, this);
        }
        return end();
    }
    
    const_iterator find(const Key& key) const {
        ListNode* node = find_node(key);
        if (node) {
            return const_iterator(node, this);
        }
        return cend();
    }
    
    friend class iterator;
    friend class const_iterator;
};

template<class Key, class T, class Hash, class Equal>
inline bool linked_hashmap<Key, T, Hash, Equal>::iterator::operator==(const typename linked_hashmap<Key, T, Hash, Equal>::const_iterator& rhs) const {
    return node == rhs.node;
}

template<class Key, class T, class Hash, class Equal>
inline bool linked_hashmap<Key, T, Hash, Equal>::iterator::operator!=(const typename linked_hashmap<Key, T, Hash, Equal>::const_iterator& rhs) const {
    return node != rhs.node;
}

}

#endif
