#include "LockedFile.h"

#ifdef WIN32
#include <share.h>
#else
#include <sys/file.h>
#endif

bool LockedFile::open(const std::string& fileName) {
    close();
#ifdef WIN32
    file = _fsopen(fileName.c_str(), "r+", _SH_DENYWR);
    if (!file) file = _fsopen(fileName.c_str(), "w+", _SH_DENYWR);
#else
    file = fopen(fileName.c_str(), "r+");
    if (!file) file = fopen(fileName.c_str(), "w+");
    if (file && flock(fileno(file), LOCK_EX | LOCK_NB) != 0) close();
#endif
    return file != nullptr;
}

void LockedFile::close() {
    if (file) fclose(file);
    file = nullptr;
}
