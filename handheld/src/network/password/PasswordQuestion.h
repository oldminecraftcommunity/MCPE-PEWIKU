#pragma once

#include <vector>

#include "PasswordMark.h"

// What the password opens, in the order in which the host asks
enum class PasswordLock : unsigned char { Server, Nick, Operator };

struct PasswordQuestion {
    PasswordLock lock = PasswordLock::Server;
    // The nick has no password yet: the player makes one up
    bool isNew = false;
    // The last answer was wrong
    bool isRepeated = false;
    PasswordMark::Salt salt = {};
    int iterations = PasswordMark::UsualIterations;
    PasswordMark::Key nonce = {};
};

struct PasswordAnswer {
    PasswordLock lock = PasswordLock::Server;
    PasswordMark::Key nonce = {};
    // The proof, or the mark of a new password
    PasswordMark::Key key = {};

    static PasswordAnswer make(const PasswordQuestion& question, const PasswordMark::Key& deviceKey) {
        PasswordAnswer answer{question.lock, PasswordMark::makeNonce()};
        answer.key = question.isNew ? PasswordMark::makeMark(deviceKey)
                                    : PasswordMark::prove(deviceKey, answer.getMessage(question));
        return answer;
    }

    bool fits(const PasswordQuestion& question, const PasswordMark& mark) const {
        return mark.check(key, getMessage(question));
    }

private:
    // The proof is good only for this question
    std::vector<unsigned char> getMessage(const PasswordQuestion& question) const {
        std::vector<unsigned char> message = {static_cast<unsigned char>(question.lock)};
        message.insert(message.end(), question.nonce.begin(), question.nonce.end());
        message.insert(message.end(), nonce.begin(), nonce.end());
        return message;
    }
};
