#pragma once

class IRakNetInstance;
class Player;
class UseItemPacket;

// A guest shows the use of an item at once and does not wait for the host. When the host refuses, the guest
// has a block that is not there and one item less
namespace RefusedUse {
/// Sends the guest the blocks and the stack that the host has
void takeBack(IRakNetInstance& network, const Player& guest, const UseItemPacket& use);
} // namespace RefusedUse
