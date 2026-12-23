#pragma once

#include <deque>
#include <string>

// The lines that the player has sent, for the up and down keys of the chat screen
class SentMessages
{
public:
    static constexpr size_t MAX_LINES = 100;

    void add(const std::string& line);

    // Replace the line with its neighbour in the history; false at the ends. The line that the player
    // has not sent comes back after the newest one
    bool older(std::string& line);
    bool newer(std::string& line);

    // The next older() gives the newest line
    void rewind();

private:
    std::deque<std::string> lines;
    size_t position = 0;
    std::string unsent;
};
