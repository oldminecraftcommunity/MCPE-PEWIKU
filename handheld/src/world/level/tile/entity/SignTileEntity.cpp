#include "SignTileEntity.h"
#include "../../../../network/packet/EntityDataPacket.h"
#include "../../Level.h"
#include "../../../../util/StringUtils.h"
SignTileEntity::SignTileEntity() : super(TileEntityType::Sign), editable(true) {
    rendererId = TR_SIGN_RENDERER;
}

bool SignTileEntity::save(CompoundTag& tag) {
    if (!super::save(tag)) return false;

    tag.putString("Text1", messages[0]);
    tag.putString("Text2", messages[1]);
    tag.putString("Text3", messages[2]);
    tag.putString("Text4", messages[3]);
    return true;
}

void SignTileEntity::load(const CompoundTag& tag) {
    editable = false;
    super::load(tag);
    loadMessages(tag);
}

void SignTileEntity::loadMessages(const CompoundTag& tag) {
    messages[0] = tag.getString("Text1");
    messages[1] = tag.getString("Text2");
    messages[2] = tag.getString("Text3");
    messages[3] = tag.getString("Text4");

    for (int i = 0; i < NUM_LINES; i++)
        limitLine(messages[i]);
}

void SignTileEntity::limitLine(std::string& line) {
    while (Util::utf8Length(line) > MAX_LINE_LENGTH)
        Util::utf8RemoveLast(line);
}

bool SignTileEntity::shouldSave() {
    return true;
}

bool SignTileEntity::isEditable() {
    return editable;
}

void SignTileEntity::setEditable(bool isEditable) {
    this->editable = isEditable;
}

Packet* SignTileEntity::getUpdatePacket() {
    EntityDataPacket* packet = new EntityDataPacket(x, y, z);
    save(packet->data);
    return packet;
}

void SignTileEntity::onUpdatePacket(const CompoundTag& tag) {
    // A broken packet has no text
    if (editable && tag.contains("Text1")) loadMessages(tag);
}

void SignTileEntity::setLevelAndPos(Level* level, int x, int y, int z) {
    super::setLevelAndPos(level, x, y, z);
    if (level->getTile(x, y, z) != Tile::sign->id) {
        remove = true;
    }
}
