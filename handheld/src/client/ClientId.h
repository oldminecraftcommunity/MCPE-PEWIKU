#ifndef NET_MINECRAFT_CLIENT__ClientId_H__
#define NET_MINECRAFT_CLIENT__ClientId_H__

#include <string>

#include "../platform/LockedFile.h"

// The id of this copy of the game: the hosts know a returning guest by it, not by the name.
// It is kept in clientId.txt, the next copies running from the same folder take clientId2.txt and so on
class ClientId
{
public:
    explicit ClientId(const std::string& folder);

    // Never 0
    int getId() const { return id; }
    // 1 for the first copy
    int getCopyNumber() const { return copyNumber; }

private:
    LockedFile file;
    int copyNumber;
    int id;
};

#endif /*NET_MINECRAFT_CLIENT__ClientId_H__*/
