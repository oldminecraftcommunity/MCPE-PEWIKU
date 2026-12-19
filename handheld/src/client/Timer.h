#ifndef NET_MINECRAFT_CLIENT__Timer_H__
#define NET_MINECRAFT_CLIENT__Timer_H__

//package net.minecraft.client;
#include "../platform/time.h"

class Timer
{
public:
	Timer(float ticksPerSecond)
	:	ticksPerSecond(ticksPerSecond),
		adjustTime(1.0f),
		timeScale(1.0f),
		passedTime(0)
	{
        lastMs = getTimeMs();
        lastMsSysTime = lastMs;
        lastTime = lastMs / 1000.0;
    }

    void advanceTime() {
        int64_t nowMs = getTimeMs();
        int64_t passedMs = nowMs - lastMs;
        int64_t msSysTime = nowMs;//System.nanoTime() / 1000000;

        if (passedMs > 1000) {
            int64_t passedMsSysTime = msSysTime - lastMsSysTime;
            if (passedMsSysTime == 0)
                passedMs = passedMsSysTime = 1;

            float adjustTimeT = static_cast<float>(passedMs) / static_cast<float>(passedMsSysTime);
            adjustTime += (adjustTimeT - adjustTime) * 0.2f;

            lastMs = nowMs;
            lastMsSysTime = msSysTime;
        }
        if (passedMs < 0) {
            lastMs = nowMs;
            lastMsSysTime = msSysTime;
        }

		double now = msSysTime / 1000.0;
        float passedSeconds = static_cast<float>((now - lastTime) * adjustTime);
        lastTime = now;

        if (passedSeconds < 0) passedSeconds = 0;
        if (passedSeconds > 1) passedSeconds = 1;
        //LOGI("passed s: %f\n", passedSeconds);

        passedTime += passedSeconds * timeScale * ticksPerSecond;

        ticks = (int) passedTime;
        passedTime -= ticks;
        if (ticks > MAX_TICKS_PER_UPDATE) ticks = MAX_TICKS_PER_UPDATE;
        a = passedTime;
    }

    /**
     * Advances time the max number of ticks per second.
     */
    void advanceTimeQuickly() {

        float passedSeconds = (float) MAX_TICKS_PER_UPDATE / (float) ticksPerSecond;

        passedTime += passedSeconds * timeScale * ticksPerSecond;
        ticks = (int) passedTime;
        passedTime -= ticks;
        a = passedTime;

        lastMs = getTimeMs();//System.currentTimeMillis();
        lastMsSysTime = lastMs;
    }

    void skipTime() {
        int64_t nowMs = getTimeMs();//System.currentTimeMillis();
        int64_t passedMs = nowMs - lastMs;
        int64_t msSysTime = nowMs;//System.nanoTime() / 1000000;

        if (passedMs > 1000) {
            int64_t passedMsSysTime = msSysTime - lastMsSysTime;
            if (passedMsSysTime == 0)
                passedMs = passedMsSysTime = 1;

            float adjustTimeT = static_cast<float>(passedMs) / static_cast<float>(passedMsSysTime);
            adjustTime += (adjustTimeT - adjustTime) * 0.2f;

            lastMs = nowMs;
            lastMsSysTime = msSysTime;
        }
        if (passedMs < 0) {
            lastMs = nowMs;
            lastMsSysTime = msSysTime;
        }

		double now = msSysTime / 1000.0;
        float passedSeconds = static_cast<float>((now - lastTime) * adjustTime);
        lastTime = now;

        if (passedSeconds < 0) passedSeconds = 0;
        if (passedSeconds > 1) passedSeconds = 1;

        passedTime += passedSeconds * timeScale * ticksPerSecond;

        ticks = (int) 0;
        if (ticks > MAX_TICKS_PER_UPDATE) ticks = MAX_TICKS_PER_UPDATE;
        passedTime -= ticks;
    }

public:
	float ticksPerSecond;
	int ticks = 0;
	float a = 0;
	float timeScale;
	float passedTime;
private:
	static const int MAX_TICKS_PER_UPDATE = 10;

	double lastTime;
	int64_t lastMs;
	int64_t lastMsSysTime;
	float adjustTime;
};

#endif /*NET_MINECRAFT_CLIENT__Timer_H__*/
