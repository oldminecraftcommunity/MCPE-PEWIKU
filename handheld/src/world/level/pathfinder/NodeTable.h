#ifndef NET_MINECRAFT_WORLD_LEVEL_PATHFINDER__NodeTable_H__
#define NET_MINECRAFT_WORLD_LEVEL_PATHFINDER__NodeTable_H__

#include "Node.h"

// The nodes of one search, found by position. Holds everything in place, without allocations
class NodeTable
{
public:
	static const int MaxNodes = 4096;

	NodeTable();

	// The node at a position, a new one the first time
	Node* get(int x, int y, int z);
	void clear();

private:
	// Twice the nodes, so that a free slot is always near
	static const int SlotBits = 13;
	static const int SlotCount = 1 << SlotBits;
	static const short EmptySlot = -1;

	static int firstSlot(int hash);

	Node nodes[MaxNodes];
	int used;
	// Indices into nodes
	short slots[SlotCount];
};

#endif /*NET_MINECRAFT_WORLD_LEVEL_PATHFINDER__NodeTable_H__*/
