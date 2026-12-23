#include "NodeTable.h"

#include <cstring>

static_assert(NodeTable::MaxNodes <= 32767, "slots hold node indices as shorts");

NodeTable::NodeTable() {
    clear();
}

Node* NodeTable::get(int x, int y, int z) {
    const Node wanted(x, y, z);
    int slot = firstSlot(wanted.hashCode());
    while (slots[slot] != EmptySlot) {
        Node& node = nodes[slots[slot]];
        if (node == wanted) return &node;
        slot = (slot + 1) & (SlotCount - 1);
    }

    slots[slot] = (short)used;
    Node& node = nodes[used++];
    node = wanted;
    return &node;
}

void NodeTable::clear() {
    used = 0;
    std::memset(slots, EmptySlot, sizeof(slots));
}

// Fibonacci hashing: positions side by side land far apart
int NodeTable::firstSlot(int hash) {
    return (int)(((unsigned int)hash * 2654435761u) >> (32 - SlotBits));
}
