#ifndef LRU_CACHE_H
#define LRU_CACHE_H

#include "CacheBase.h"
#include "DoublyLinkedList.h"
#include <unordered_map>
#include <iostream>

class LRUCache : public CacheBase
{
private:
    DoublyLinkedList list;
    std::unordered_map<int, Node*> table;

public:
    LRUCache(int cap) : CacheBase(cap)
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
        Node* node = it->second;
        list.move_to_front(node); // 방금 썼으니 맨 앞으로 이동
        return node->value;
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
            // 이미 있는 키면 값 갱신 후 맨 앞으로 이동
            Node* node = it->second;
            node->value = value;
            list.move_to_front(node);
            return;
        }

        // 캐시가 꽉 찼으면 가장 오래된 노드(맨 뒤) 제거
        if (list.size() == capacity)
        {
            Node* evicted = list.pop_back();
            table.erase(evicted->key);
            delete evicted;
        }

        // 새 노드 생성 후 맨 앞에 삽입
        Node* new_node = new Node(key, value);
        list.push_front(new_node);
        table[key] = new_node;
    }

    std::string name() const override
    {
        return "LRU (Hash + List)";
    }

    // 디버깅용: 현재 캐시 상태 출력 (최신 -> 오래된 순)
    void print_state() const
    {
        std::cout << "[LRU] ";
        Node* curr = list.get_first();
        while (curr != nullptr && curr != list.get_tail_dummy())
        {
            std::cout << curr->key << " ";
            curr = curr->next;
        }
        std::cout << "\n";
    }
};

#endif