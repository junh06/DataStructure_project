#ifndef NODE_H
#define NODE_H

struct Node
{
    int key;
    int value;
    bool is_protected; // SLRU에서 보호 구역 여부 구분용 (일반 LRU에서는 미사용)
    Node* prev;
    Node* next;

    Node(int k = 0, int v = 0)
        : key(k), value(v), is_protected(false), prev(nullptr), next(nullptr)
    {
    }
};

#endif