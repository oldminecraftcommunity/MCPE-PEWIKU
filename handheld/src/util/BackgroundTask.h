#pragma once

#include <chrono>
#include <future>
#include <thread>
#include <utility>

// A long calculation on a thread of its own: the game goes on and takes the result in one of the next ticks
template <class Result> class BackgroundTask
{
public:
    /// Nothing is calculated
    BackgroundTask() = default;
    /// @param work Must not use anything of the game. It ends by itself when nobody needs the result any more
    template <class Work> explicit BackgroundTask(Work work) {
        std::packaged_task<Result()> task(std::move(work));
        result = task.get_future();
        std::thread(std::move(task)).detach();
    }

    /// Until take()
    bool isRunning() const { return result.valid(); }
    bool isReady() const {
        return result.valid() && result.wait_for(std::chrono::seconds(0)) == std::future_status::ready;
    }
    void wait() const {
        if (result.valid()) result.wait();
    }
    /// Waits for the result, too
    Result take() { return result.get(); }

private:
    std::future<Result> result;
};
