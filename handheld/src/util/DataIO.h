#ifndef DATAIO_H__
#define DATAIO_H__

#include <cstring>
#include <string>
#include <climits>

#include "../platform/log.h"

// Interface for writing primitives to a stream
class IDataOutput
{
public:
    virtual ~IDataOutput() = default;

    // A "Pascal" string: a 16-bit length and the characters
    virtual void writeString(const std::string& v) = 0;
    virtual void writeFloat(float v) = 0;

    virtual void writeByte(char v) = 0;
    virtual void writeShort(short v) = 0;
    virtual void writeInt(int v) = 0;

    virtual void writeBytes(const void* data, int bytes) = 0;
};

// Interface for reading primitives from a stream
class IDataInput
{
public:
    virtual ~IDataInput() = default;

    virtual std::string readString() = 0;
    virtual float readFloat() = 0;

    virtual char readByte() = 0;
    virtual short readShort() = 0;
    virtual int readInt() = 0;

    virtual void readBytes(void* data, int bytes) = 0;
    virtual int bytesLeft() const = 0;
};

/**
 * Redirects all calls to writeBytes
 */
class BytesDataOutput : public IDataOutput
{
public:
    void writeString(const std::string& v) override;
    void writeFloat(float v) override { writeBytes(&v, 4); }
    void writeByte(char v) override { writeBytes(&v, 1); }
    void writeShort(short v) override { writeBytes(&v, 2); }
    void writeInt(int v) override { writeBytes(&v, 4); }
    void writeBytes(const void* data, int bytes) override = 0;
};

/**
 * Redirects all calls to readBytes
 */
class BytesDataInput : public IDataInput
{
public:
    std::string readString() override;
    float readFloat() override {
        float o = 0;
        readBytes(&o, 4);
        return o;
    }
    char readByte() override {
        char o = 0;
        readBytes(&o, 1);
        return o;
    }
    short readShort() override {
        short o = 0;
        readBytes(&o, 2);
        return o;
    }
    int readInt() override {
        int o = 0;
        readBytes(&o, 4);
        return o;
    }
    void readBytes(void* data, int bytes) override = 0;
};

#endif /*DATAIO_H__*/
