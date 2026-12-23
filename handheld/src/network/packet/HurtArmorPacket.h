#ifndef NET_MINECRAFT_NETWORK_PACKET__HurtArmorPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__HurtArmorPacket_H__

#include "../Packet.h"

class HurtArmorPacket : public Packet
{
public:
    HurtArmorPacket() = default;

    HurtArmorPacket(int dmg) : dmg(static_cast<signed char>(dmg)) {}

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_HURTARMOR));

        bitStream->Write(dmg);
    }

    void read(RakNet::BitStream* bitStream) override { bitStream->Read(dmg); }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, (HurtArmorPacket*)this);
    }

    signed char dmg = 0;
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__HurtArmorPacket_H__*/
