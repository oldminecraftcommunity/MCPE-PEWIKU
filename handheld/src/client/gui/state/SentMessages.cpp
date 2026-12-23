#include "SentMessages.h"

void SentMessages::add(const std::string& line) {
    lines.push_back(line);
    if (lines.size() > MAX_LINES) lines.pop_front();
    rewind();
}

bool SentMessages::older(std::string& line) {
    if (position == 0) return false;
    if (position == lines.size()) unsent = line;
    line = lines[--position];
    return true;
}

bool SentMessages::newer(std::string& line) {
    if (position == lines.size()) return false;
    ++position;
    line = position == lines.size() ? unsent : lines[position];
    return true;
}

void SentMessages::rewind() {
    position = lines.size();
    unsent.clear();
}
