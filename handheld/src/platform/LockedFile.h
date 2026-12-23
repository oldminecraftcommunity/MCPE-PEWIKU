#ifndef PLATFORM__LockedFile_H__
#define PLATFORM__LockedFile_H__

#include <cstdio>
#include <string>

// A file that only one program can hold. The system lets it go even after a crash
class LockedFile
{
public:
    LockedFile() : file(nullptr) {}
    ~LockedFile() { close(); }
    LockedFile(const LockedFile&) = delete;
    LockedFile& operator=(const LockedFile&) = delete;

    // Makes the file if there is none. False when it is held already or can't be written
    bool open(const std::string& fileName);
    void close();

    // NULL when there is no open file
    FILE* get() { return file; }

private:
    FILE* file;
};

#endif /*PLATFORM__LockedFile_H__*/
