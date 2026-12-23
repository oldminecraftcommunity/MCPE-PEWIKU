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

StopwatchNLast::StopwatchNLast(int numMeasurements) : n(numMeasurements), k(0), sum(0) {
    t = new float[n];
    memset(t, 0, n * sizeof(float));
}

StopwatchNLast::~StopwatchNLast() {
    delete[] t;
}

float StopwatchNLast::stop() {
    float total = Stopwatch::stop();
    float curr = Stopwatch::getLast();

    float toDelete = t[k];
    if (++k == n) k = 0;
    t[k] = curr;

    sum += (curr - toDelete);

    return total;
}

void StopwatchNLast::print(const std::string& prepend /*= ""*/) {
    LOGV(
        "{}\tTime (AVGms for the last {} runs): {:f} (Max: {:f})\n", prepend, n, (1000.0f * sum / n), 1000.0f * getMax()
    );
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

//
// StopwatchHandler - a collection of StopWatch:es
//
Stopwatch& StopwatchHandler::get(const std::string& s) {
    Map::iterator it = _map.find(s);
    if (it != _map.end()) return *it->second;

    Stopwatch* watch = new Stopwatch;
    _map.insert(make_pair(s, watch));
    return *watch;
}

void StopwatchHandler::clear(const std::string& s) {
    Map::iterator it = _map.find(s);
    if (it != _map.end()) {
        delete it->second;
    }
    _map.erase(s);
}

void StopwatchHandler::clearAll() {
    for (Map::iterator it = _map.begin(); it != _map.end(); ++it)
        delete it->second;
    _map.clear();
}

void StopwatchHandler::print() {
    for (Map::iterator it = _map.begin(); it != _map.end(); ++it) {
        it->second->print(it->first.c_str());
    }
}

void StopwatchHandler::printEvery(int n) {
    if (++_printcounter >= n) {
        _printcounter = 0;
        print();
    }
}
