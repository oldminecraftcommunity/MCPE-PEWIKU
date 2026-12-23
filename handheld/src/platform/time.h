#ifndef TIME_H__
#define TIME_H__

#include <cstdint>
#include <string>
#include <map>
#include "log.h"

// Both count from the first call of either.
double getTimeS();
int64_t getTimeMs();

int64_t getEpochTimeS();

void sleepMs(int ms);

class Stopwatch
{
public:
    Stopwatch();
    virtual ~Stopwatch() = default;

    void start();
    /** Returns the total number of seconds and stops the clock */
    virtual float stop();
    /* Returns the total number of seconds, but wont stop the clock */
    virtual float stopContinue();
    /** Returns the last measured time interval in seconds */
    float getLast();
    /** Returns the total measured time in seconds */
    float getTotal();
    /** Returns the maximum time between start() and stop() */
    float getMax();
    /** Returns the number of times the watch has been started and stopped */
    int getCount();

    void reset();
    void printEvery(int n, const std::string& prepend = "");
    virtual void print(const std::string& prepend = "");

private:
    double _st;
    float _tt;
    float _last = 0;
    float _max;
    int _count;
    int _printcounter;
};

class SwStartStopper
{
public:
    SwStartStopper(Stopwatch& stopwatch) : _stopwatch(stopwatch) { _stopwatch.start(); }

    ~SwStartStopper() { _stopwatch.stop(); }

private:
    Stopwatch& _stopwatch;
};

class SwStopper
{
public:
    SwStopper(Stopwatch& stopwatch) : _stopwatch(stopwatch) {}

    ~SwStopper() { _stopwatch.stop(); }

private:
    Stopwatch& _stopwatch;
};

class StopwatchHandler
{
    using Map = std::map<std::string, Stopwatch*>;

public:
    StopwatchHandler() : _printcounter(0) {}
    ~StopwatchHandler() { clearAll(); }
    Stopwatch& get(const std::string& s);
    void clear(const std::string& s);
    void clearAll();
    void print();
    void printEvery(int n);

private:
    Map _map;
    int _printcounter;
};

class StopwatchNLast : public Stopwatch
{
public:
    StopwatchNLast(int numMeasurements);
    ~StopwatchNLast() override;

    float stop() override;

    void print(const std::string& prepend = "") override;

private:
    int n;
    int k;
    float* t;
    float sum;

    Stopwatch sw;
};

#endif /*TIME_H__*/
