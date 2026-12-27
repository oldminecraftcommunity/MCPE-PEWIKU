#pragma once

#include "MessageScreen.h"
#include "loading/LoadingProgress.h"
#include "loading/LoadingState.h"

// While a world is built or loaded, or the game joins a server. Joining can be cancelled at any stage.
class ProgressScreen : public MessageScreen
{
public:
    // The subject is the name of the world or the server
    explicit ProgressScreen(Loading::Purpose purpose = Loading::Purpose::SavedWorld, const std::string& subject = "");

    void init() override;
    void tick() override;
    void render(int xm, int ym, float a) override;
    bool renderGameBehind() override { return false; }

private:
    void refresh();
    // The host waits for the password as long as the player needs
    void askPassword();
    // The connection ends once the world is not being built
    void cancel();
    void watchChunks();
    void leaveFor(Screen* next);

    const Loading::Purpose purpose;
    LoadingProgress progress;
    Loading::State state;
    double startTime = 0;
    double waitTime = 0; // since when the server has been silent
    bool hasPassword = false;
    TextButton* cancelButton = nullptr;
    bool isCancelled = false;
    bool isLeaving = false;
    int lastChunks = -1;
    double lastChunkTime = 0;
};
