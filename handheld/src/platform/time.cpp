#include "time.h"
#include <chrono>
#include <cstdio>
#include <cstring>
#include <ctime>

#ifdef WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace {

using Clock = std::chrono::steady_clock;

// Time since the first call. The start is set on that call, so it is ready even for static
// initialisers in other files.
Clock::duration elapsed() {
    static const Clock::time_point start = Clock::now();
    return Clock::now() - start;
}

} // namespace

double getTimeS() {
    return std::chrono::duration<double>(elapsed()).count();
}

int64_t getTimeMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(elapsed()).count();
}

void sleepMs(int ms) {
#ifdef WIN32
    Sleep(ms);
#else
    usleep(ms * 1000);
#endif
}

int64_t getEpochTimeS() {
    return std::time(nullptr);
}

//
// Stopwatch
//
Stopwatch::Stopwatch() : _count(0), _printcounter(0) {
    reset();
}

void Stopwatch::start() {
    _st = getTimeS();
}

float Stopwatch::stop() {
    if (_st == -1) return 0;
    _last = static_cast<float>(getTimeS() - _st);
    if (_last > _max) _max = _last;
    _tt += _last;
    _st = -1;
    ++_count;
    return _tt;
}

float Stopwatch::stopContinue() {
    if (_st == -1) return 0;
    const double now = getTimeS();
    _last = static_cast<float>(now - _st);
    if (_last > _max) _max = _last;
    _tt += _last;
    _st = now;
    ++_count;
    return _tt;
}

float Stopwatch::getLast() {
    return _last;
}

float Stopwatch::getTotal() {
    return _tt;
}

float Stopwatch::getMax() {
    return _max;
}

int Stopwatch::getCount() {
    return _count;
}

void Stopwatch::reset() {
    _st = -1;
    _tt = 0;
    _max = 0;
}

void Stopwatch::printEvery(int n, const std::string& prepend /*= ""*/) {
    if (++_printcounter >= n) {
        _printcounter = 0;
        print(prepend);
    }
}

void Stopwatch::print(const std::string& prepend /*= ""*/) {
    if (!_count) return;
    LOGV(
        "{}\tTime (AVGms/LTs(MAXs)/TTs, C) : {:.3f}/{:.6f}({:.6f})/{:.4f}, {}\n", prepend, (1000.0f * _tt / _count),
        _last, _max, _tt, _count
    );
}
