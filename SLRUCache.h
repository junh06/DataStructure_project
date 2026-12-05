#ifndef SLRU_CACHE_H
#define SLRU_CACHE_H

#include "CacheBase.h"
#include "DoublyLinkedList.h"
#include <unordered_map>
#include <iostream>
#include <string>

class SLRUCache : public CacheBase
{
private:
    DoublyLinkedList probation_list; // 대기 구역 (1회 호출된 데이터)
    DoublyLinkedList protected_list; // 보호 구역 (2회 이상 호출된 데이터)
    std::unordered_map<int, Node*> table;

    int probation_cap;
    int protected_cap;
    double ratio;

    // 대기 구역 노드를 보호 구역으로 승격 (꽉 찼으면 강등 처리 포함)
    void promote_to_protected(Node* node)
    {
        if (protected_cap <= 0)
        {
            probation_list.push_front(node);
            return;
        }

        // 보호 구역이 꽉 찼으면 맨 뒤 노드를 대기 구역 맨 앞으로 강등
        if (protected_list.size() == protected_cap)
        {
            Node* demoted = protected_list.pop_back();
            demoted->is_protected = false;

            // 대기 구역도 꽉 찼다면 대기 구역 맨 뒤 노드를 최종 삭제
            if (probation_list.size() == probation_cap)
            {
                Node* evicted = probation_list.pop_back();
                table.erase(evicted->key);
                delete evicted;
            }

            probation_list.push_front(demoted);
        }

        node->is_protected = true;
        protected_list.push_front(node);
    }

public:
    SLRUCache(int cap, double protected_ratio = 0.5)
        : CacheBase(cap), ratio(protected_ratio)
    {
        protected_cap = static_cast<int>(cap * protected_ratio);
        probation_cap = cap - protected_cap;

        // 용량이 2 이상일 때 어느 한쪽 구역이 0이 되지 않도록 보정
        if (cap >= 2)
        {
            if (protected_cap == 0)
            {
                protected_cap = 1;
                probation_cap = cap - 1;
            }
            else if (probation_cap == 0)
            {
                probation_cap = 1;
                protected_cap = cap - 1;
            }
        }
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

        if (node->is_protected)
        {
            // 이미 보호 구역에 있으면 보호 구역 맨 앞으로 이동
            protected_list.move_to_front(node);
        }
        else
        {
            // 대기 구역에서 Hit -> 대기 구역에서 빼서 보호 구역으로 승격
            probation_list.remove_node(node);
            promote_to_protected(node);
        }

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
            Node* node = it->second;
            node->value = value;

            if (node->is_protected)
            {
                protected_list.move_to_front(node);
            }
            else
            {
                probation_list.remove_node(node);
                promote_to_protected(node);
            }
            return;
        }

        // 새 데이터는 무조건 대기 구역으로 진입
        if (probation_list.size() == probation_cap)
        {
            Node* evicted = probation_list.pop_back();
            table.erase(evicted->key);
            delete evicted;
        }

        Node* new_node = new Node(key, value); // is_protected = false
        probation_list.push_front(new_node);
        table[key] = new_node;
    }

    std::string name() const override
    {
        int pct = static_cast<int>(ratio * 100);
        return "SLRU (Protected " + std::to_string(pct) + "%)";
    }

    // 디버깅용: 보호 구역과 대기 구역 상태를 나란히 출력
    void print_state() const
    {
        std::cout << "[Protected(" << protected_list.size() << "/" << protected_cap << "): ";
        Node* curr = protected_list.get_first();
        while (curr != nullptr && curr != protected_list.get_tail_dummy())
        {
            std::cout << curr->key << " ";
            curr = curr->next;
        }

        std::cout << "| Probation(" << probation_list.size() << "/" << probation_cap << "): ";
        curr = probation_list.get_first();
        while (curr != nullptr && curr != probation_list.get_tail_dummy())
        {
            std::cout << curr->key << " ";
            curr = curr->next;
        }
        std::cout << "]\n";
    }
};

#endif