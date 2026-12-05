#ifndef DOUBLY_LINKED_LIST_H
#define DOUBLY_LINKED_LIST_H

#include "Node.h"

class DoublyLinkedList
{
private:
    Node* head; // 시작 노드
    Node* tail; // 끝 노드
    int count;

public:
    DoublyLinkedList()
    {
        head = new Node();
        tail = new Node();
        head->next = tail;
        tail->prev = head;
        count = 0;
    }

    ~DoublyLinkedList()
    {
        Node* curr = head;
        while (curr != nullptr)
        {
            Node* next_node = curr->next;
            delete curr;
            curr = next_node;
        }
    }

    // 노드를 리스트 맨 앞(head 바로 뒤)에 삽입: O(1)
    void push_front(Node* node)
    {
        node->next = head->next;
        node->prev = head;
        head->next->prev = node;
        head->next = node;
        count++;
    }

    // 특정 노드를 리스트에서 연결만 끊어냄 (메모리 delete 안 함): O(1)
    void remove_node(Node* node)
    {
        node->prev->next = node->next;
        node->next->prev = node->prev;
        node->prev = nullptr;
        node->next = nullptr;
        count--;
    }

    // 기존 노드를 맨 앞으로 이동: O(1)
    void move_to_front(Node* node)
    {
        remove_node(node);
        push_front(node);
    }

    // 가장 오래된 노드(tail 바로 앞)를 연결 끊어서 반환: O(1)
    Node* pop_back()
    {
        if (count == 0)
        {
            return nullptr;
        }

        Node* last = tail->prev;
        remove_node(last);
        return last;
    }

    int size() const
    {
        return count;
    }

    bool empty() const
    {
        return count == 0;
    }

    // 단순 리스트 LRU(O(N)) 탐색 및 디버깅용
    Node* get_first() const
    {
        return (count == 0) ? nullptr : head->next;
    }

    Node* get_tail_dummy() const
    {
        return tail;
    }
};

#endif