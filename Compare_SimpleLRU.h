#ifndef SIMPLE_LRU_H
#define SIMPLE_LRU_H

#include "CacheBase.h"
#include "DoublyLinkedList.h"
#include <string>

class SimpleLRU : public CacheBase
{
private:
    DoublyLinkedList list;

    // 해시 없이 처음부터 끝까지 선형 탐색: O(N)
    Node* find_node(int key) const
    {
        Node* curr = list.get_first();
        while (curr != nullptr && curr != list.get_tail_dummy())
        {
            if (curr->key == key)
            {
                return curr;
            }
            curr = curr->next;
        }
        return nullptr;
    }

public:
    SimpleLRU(int cap) : CacheBase(cap)
    {
    }

    int get(int key) override
    {
        Node* node = find_node(key);
        if (node == nullptr)
        {
            misses++;
            return -1;
        }

        hits++;
        list.move_to_front(node);
        return node->value;
    }

    void put(int key, int value) override
    {
        if (capacity <= 0)
        {
            return;
        }

        Node* node = find_node(key);
        if (node != nullptr)
        {
            node->value = value;
            list.move_to_front(node);
            return;
        }

        if (list.size() == capacity)
        {
            Node* evicted = list.pop_back();
            delete evicted;
        }

        Node* new_node = new Node(key, value);
        list.push_front(new_node);
    }

    std::string name() const override
    {
        return "Simple LRU (List Only)";
    }
};

#endif