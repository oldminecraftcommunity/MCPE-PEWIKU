#ifndef DATAIO_H__
#define DATAIO_H__

#include <cstring>
#include <string>
#include <climits>

#include "../platform/log.h"

// Interface for writing primitives to a stream
class IDataOutput {
public:
	virtual ~IDataOutput() = default;

	// Write a "Pascal" string [Len(Short)][Characters, len={strlen()-1,s.length()}]
	//virtual void writePStr(const char* v, int len = -1) = 0;
	//virtual void writeCStr(const char* v, int len = -1) = 0;
	virtual void writeString(const std::string& v) = 0;
	virtual void writeFloat(float v)	= 0;
	virtual void writeDouble(double v)	= 0;

	virtual void writeByte(char v)		= 0;
	virtual void writeShort(short v)	= 0;
	virtual void writeInt(int v)		= 0;
	virtual void writeLongLong(long long v) = 0;

	virtual void writeBytes(const void* data, int bytes) = 0;
};


// Interface for reading primitives from a stream
class IDataInput {
public:
	virtual ~IDataInput() = default;

	virtual std::string readString() = 0;
	//virtual void		readPStr(char**) = 0;
	//virtual void		readCStr(char** s, int len = -1) = 0;
	virtual float		readFloat()		= 0;
	virtual double		readDouble()	= 0;

	virtual char		readByte()		= 0;
	virtual short		readShort()		= 0;
	virtual int			readInt()		= 0;
	virtual long long	readLongLong()	= 0;

	virtual void		readBytes(void* data, int bytes) = 0;
	virtual int			bytesLeft() const = 0;
};

/**
 * Redirects all calls to writeBytes
 */
class BytesDataOutput: public IDataOutput {
public:
	//virtual void writePStr(const char* v, int len = -1);
	//virtual void writeCStr(const char* v, int len = -1);
	void writeString(const std::string& v) override;
	void writeFloat(float v) override {
		writeBytes(&v, 4);
	}
	void writeDouble(double v) override {
		writeBytes(&v, 8);
	}
	void writeByte(char v) override {
		writeBytes(&v, 1);
	}
	void writeShort(short v) override {
		writeBytes(&v, 2);
	}
	void writeInt(int v) override {
		writeBytes(&v, 4);
	}
	void writeLongLong(long long v) override {
		writeBytes(&v, 8);
	}
	void writeBytes(const void* data, int bytes) override = 0;
};

/**
 * Redirects all calls to readBytes
 */
class BytesDataInput: public IDataInput {
public:
	//virtual void readPStr(char** s);
	//virtual void readCStr(char* s, int len = -1);
	std::string readString() override;
	float readFloat() override	{
		float o = 0;
		readBytes(&o, 4);
		return o;
	}
	double readDouble() override {
		double o = 0;
		readBytes(&o, 8);
		return o;
	}
	char readByte() override	{
		char o = 0;
		readBytes(&o, 1);
		return o;
	}
	short readShort() override	{
		short o = 0;
		readBytes(&o, 2);
		return o;
	}
	int readInt() override	{
		int o = 0;
		readBytes(&o, 4);
		return o;
	}
	long long readLongLong() override {
		long long o = 0;
		readBytes(&o, 8);
		return o;
	}
	void readBytes(void* data, int bytes) override = 0;
};

//class MemoryDataInput: public BytesDataInput {
//public:
//	MemoryDataInput(const char* data, int size)
//	:	_buffer(data),
//		_size(size),
//		_index(0)
//	{}
//	MemoryDataInput(const unsigned char* data, int size)
//	:	_buffer((const char*)data),
//		_size(size),
//		_index(0)
//	{}
//
//	void readBytes(void* data, int bytes) {
//		if (bytes <= 0) {
//			if (bytes < 0) LOGE("Error: {} bytes NOT read @ MemoryDataInput::readBytes!\n", bytes);
//			return;
//		}
//		int left = _size - _index;
//		if (bytes > left) {
//			LOGE("ERROR: Not enough bytes left in buffer @ MemoryDataInput::readBytes ({}/{}).\n", bytes, left);
//			_index = _size;
//			return;
//		}
//		memcpy((char*)data, &_buffer[_index], bytes);
//		_index += bytes;
//	}
//
//private:
//	int _index;
//	int _size;
//	const char* _buffer;
//};
//
//
//class MemoryDataOutput: public BytesDataOutput {
//public:
//	MemoryDataOutput(char* data, int size)
//	:	_buffer(data),
//		_size(size),
//		_index(0)
//	{}
//	MemoryDataOutput(unsigned char* data, int size)
//	:	_buffer((char*)data),
//		_size(size),
//		_index(0)
//	{}
//
//	void writeBytes(const void* data, int bytes) {
//		if (bytes <= 0) {
//			LOGW("Warning: {} bytes read @ MemoryDataOutput::writeBytes!\n", bytes);
//			return;
//		}
//		int left = _size - _index;
//		if (bytes > left) {
//			LOGE("ERROR: Not enough bytes left in buffer @ MemoryDataOutput::writeBytes ({}/{}).\n", bytes, left);
//			_index = _size;
//			return;
//		}
//		memcpy(&_buffer[_index], (const char*)data, bytes);
//		_index += bytes;
//	}
//
//private:
//	int _index;
//	int _size;
//	char* _buffer;
//};


class PrintStream {
public:
	void print(const std::string& s) {
	}
	void println(const std::string& s) {
		print(s); print("\n");
	}
};

class FileError {
public:
	static constexpr int NOT_OPENED = 1;
	static constexpr int NOT_FULLY_HANDLED = 2;
};
//
//class FileIO {
//public:
//	FileIO(const std::string& filePath, const char* mode)
//	:	_filePath(filePath),
//		_opened(false),
//		_errCode(0),
//		_fp(0),
//		_doClose(true)
//	{
//		if (mode)
//			openWithMode(mode);
//	}
//	FileIO(FILE* fp)
//	:	_filePath("<fp>"),
//		_opened(fp != NULL),
//		_errCode(0),
//		_fp(fp),
//		_doClose(false)
//	{}
//
//	~FileIO() {
//		if (_doClose)
//			close();
//	}
//
//	bool isValid() {
//		return _opened;
//	}
//
//	int getError() {
//		int err = _errCode;
//		_errCode = 0;
//		return err;
//	}
//
//	bool close() {
//		if (!_fp)
//			return false;
//
//		fclose(_fp);
//		_fp = NULL;
//		_opened = false;
//		return true;
//	}
//
//protected:
//	void openWithMode(const char* mode) {
//		if (_fp) return;
//		_fp = fopen(_filePath.c_str(), mode);
//		_opened = (_fp != NULL);
//	}
//
//	std::string _filePath;
//	int  _errCode;
//	bool _opened;
//	bool _doClose;
//
//	FILE* _fp;
//};
//
//class FileDataOutput: public BytesDataOutput, public FileIO
//{
//public:
//	FileDataOutput(const std::string& filePath)
//	:	FileIO(filePath, "wb"),
//		bytesWritten(0)
//	{
//	}
//	FileDataOutput(FILE* fp)
//	:	FileIO(fp),
//		bytesWritten(0)
//	{}
//
//	virtual void writeBytes(const void* data, int bytes) {
//		if (!_fp) {
//			_errCode |= FileError::NOT_OPENED;
//			return;
//		}
//
//		int bytesWritten = fwrite(data, 1, bytes, _fp);
//		if (bytesWritten != bytes)
//			_errCode |= FileError::NOT_FULLY_HANDLED;
//
//		this->bytesWritten += bytesWritten;
//	}
//
//	int bytesWritten;
//};
//
//class FileDataInput: public BytesDataInput, public FileIO
//{
//public:
//	FileDataInput(const std::string& filePath)
//	:	FileIO(filePath, "rb")
//	{
//	}
//	FileDataInput(FILE* fp)
//	:	FileIO(fp)
//	{}
//
//	virtual void readBytes(void* data, int bytes) {
//		if (!_fp) {
//			_errCode |= FileError::NOT_OPENED;
//			return;
//		}
//
//		if (fread(data, 1, bytes, _fp) != bytes)
//			_errCode |= FileError::NOT_FULLY_HANDLED;
//	}
//};

#endif /*DATAIO_H__*/
