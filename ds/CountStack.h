#pragma once
#include <iostream>
#include "StackADT.h"
#include "PrintItem.h"

// Stack derived from the lab StackADT, built with linked nodes so it has NO size limit
// (the input file can have any number of cars).  Same functions as the lab ArrayStack
// plus GetCount() and print().
template <typename T>
class CountStack : public StackADT<T>
{
private:
    struct StackNode
    {
        T item;
        StackNode* next;
    };
    StackNode* topPtr;
    int count;

    CountStack(const CountStack<T>&);                 // copying is not allowed (declared, never defined)
    CountStack<T>& operator=(const CountStack<T>&);

public:
    CountStack() : topPtr(nullptr), count(0) {}

    ~CountStack()
    {
        T tmp;
        while (pop(tmp)) {}
    }

    bool isEmpty() const { return topPtr == nullptr; }

    bool push(const T& newEntry)
    {
        StackNode* n = new StackNode;
        n->item = newEntry;
        n->next = topPtr;
        topPtr = n;
        count++;
        return true;
    }

    bool pop(T& topEntry)
    {
        if (isEmpty()) return false;
        StackNode* tmp = topPtr;
        topEntry = tmp->item;
        topPtr = tmp->next;
        delete tmp;
        count--;
        return true;
    }

    bool peek(T& topEntry) const
    {
        if (isEmpty()) return false;
        topEntry = topPtr->item;
        return true;
    }

    int GetCount() const { return count; }

    // prints from the top (latest) down, removes nothing
    void print(int mode = 0, int limit = -1, const char* sep = " ") const
    {
        int printed = 0;
        for (StackNode* cur = topPtr; cur && (limit < 0 || printed < limit); cur = cur->next, printed++)
        {
            if (printed > 0) std::cout << sep;
            printItem(std::cout, cur->item, mode);
        }
    }
};
