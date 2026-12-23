#include "DataIO.h"

//
// BytesDataOutput
//

void BytesDataOutput::writeString(const std::string& v) {
    // Vanilla MCPE reads the length as a signed short, so a longer string is cut.
    const size_t length = v.length() < static_cast<size_t>(SHRT_MAX) ? v.length() : SHRT_MAX;
    writeShort(static_cast<short>(length));
    writeBytes(v.data(), static_cast<int>(length));
    //LOGI("Writing: {} bytes as String: {}\n", v.length(), v);
}

//
// BytesDataInput
//
std::string BytesDataInput::readString() {
    // Unsigned: other writers allow up to 65535 bytes.
    const int len = static_cast<unsigned short>(readShort());
    std::string out(len, '\0');
    if (len > 0) readBytes(&out[0], len);
    return out;
}
