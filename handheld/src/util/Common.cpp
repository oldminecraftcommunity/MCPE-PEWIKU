#include "Common.h"
#include "../SharedConstants.h"
#include <sstream>
#include <ctime>
#ifdef __linux__
#include <sys/time.h>
#endif

namespace Common {
std::string getGameVersionString() {
    return "v" + getGameVersionStringNet() + " alpha";
}

std::string getGameVersionStringNet() {
    std::stringstream ss;
    ss << SharedConstants::MajorVersion << "." << SharedConstants::MinorVersion << "." << SharedConstants::PatchVersion;
    if (SharedConstants::RevisionVersion > 0) {
        ss << "." << SharedConstants::RevisionVersion;
    }
    return ss.str();
}

int getRawTimeS() {
#ifdef WIN32
    return (int)time(nullptr);
#else
    struct timeval _time;
    gettimeofday(&_time, 0);
    return _time.tv_sec;
#endif
}
} // namespace Common
