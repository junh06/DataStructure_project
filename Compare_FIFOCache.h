#ifndef FIFO_CACHE_H
#define FIFO_CACHE_H

#include "CacheBase.h"
#include "DoublyLinkedList.h"
#include <unordered_map>
#include <string>

class FIFOCache : public CacheBase
{
private:
    DoublyLinkedList list;
    std::unordered_map<int, Node*> table;

public:
    FIFOCache(int cap) : CacheBase(cap)
    {
    }

    int get(int key) override
    {
        auto it = table.find(key);
        if (it == table.end())
        {
            misses++;
            return -1;
        }

        hits++;
        // FIFO는 재호출되어도 순서를 바꾸지 않음
        return it->second->value;
    }

    void put(int key, int value) override
    {
        if (capacity <= 0)
        {
            return;
        }

        auto it = table.find(key);
        if (it != table.end())
        {
            // 값만 갱신하고 순서는 유지
            it->second->value = value;
            return;
        }

        if (list.size() == capacity)
        {
            Node* evicted = list.pop_back();
            table.erase(evicted->key);
            delete evicted;
        }

        Node* new_node = new Node(key, value);
        list.push_front(new_node);
        table[key] = new_node;
    }

    std::string name() const override
    {
        return "FIFO (Hash + List)";
    }
};

#endif