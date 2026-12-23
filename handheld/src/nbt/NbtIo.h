#ifndef COM_MOJANG_NBT__NbtIo_H__
#define COM_MOJANG_NBT__NbtIo_H__

#include <optional>
#include <span>
#include <vector>

#include "Tag.h"

// The bytes of MCPE: little-endian numbers, a string is a 16-bit length and its bytes
namespace NbtIo {

// The root has an empty name
std::vector<unsigned char> write(const CompoundTag& root);
// Cut or broken data gives the tags before the break. Nothing when it does not start with a compound
std::optional<CompoundTag> read(std::span<const unsigned char> bytes);
// False if something is missing, broken or left over
bool isWhole(std::span<const unsigned char> bytes);

} // namespace NbtIo

#endif /*COM_MOJANG_NBT__NbtIo_H__*/
