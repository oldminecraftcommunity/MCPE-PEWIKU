#include "ProgressScreen.h"
#include "DisconnectionScreen.h"
#include "loading/LoadingProbe.h"
#include "loading/ServerJoin.h"
#include "world/PasswordWindow.h"
#include "../../Minecraft.h"
#include "../../../locale/I18n.h"
#include "../../../network/password/PasswordPrompt.h"
#include "../../../platform/time.h"

using Loading::Purpose;
using Loading::Stage;

static const char* getTitleKey(Purpose purpose) {
    switch (purpose) {
    case Purpose::NewWorld: return "loadingScreen.create";
    case Purpose::Server: return "loadingScreen.join";
    default: return "loadingScreen.load";
    }
}

ProgressScreen::ProgressScreen(Purpose purpose, const std::string& subject)
    : MessageScreen(I18n::get(getTitleKey(purpose)), subject), purpose(purpose), progress(purpose) {
    setBody(progress);
    if (purpose == Purpose::Server)
        cancelButton = &addAnswer(I18n::get("gui.cancel"), ButtonColor::Grey, [this](Minecraft&) { cancel(); });
}

void ProgressScreen::init() {
    startTime = waitTime = getTimeS();
    refresh();
}

void ProgressScreen::refresh() {
    if (isLeaving) return;
    Loading::State read = LoadingProbe::read(*minecraft);
    if (hasPassword && read.stage == Stage::LoggingIn) read.stage = Stage::CheckingPassword;
    state = Loading::advance(state, read);
    progress.show(state, (int)(getTimeS() - startTime));
}

void ProgressScreen::cancel() {
    isCancelled = true;
    cancelButton->active = false;
}

void ProgressScreen::askPassword() {
    const PasswordPrompt* prompt = minecraft->getPasswordPrompt();
    // The rights of an operator wait until the world is there
    if (!prompt || !prompt->isOpen() || prompt->getQuestion().lock == PasswordLock::Operator) return;
    hasPassword = true;
    answerHost(*this, *minecraft, false, [this] { cancel(); });
}

void ProgressScreen::leaveFor(Screen* next) {
    isLeaving = true;
    minecraft->setScreen(next);
}

void ProgressScreen::tick() {
    MessageScreen::tick();
    refresh();
    if (isLeaving) return;
    if (isCancelled) {
        if (ServerJoin::leave(*minecraft)) {
            isLeaving = true;
            ServerJoin::showServers(*minecraft);
        }
        return;
    }
    if (state.stage == Stage::Done) {
        leaveFor(nullptr);
        return;
    }
    if (purpose != Purpose::Server) return;

    if (!isAsking()) askPassword();
    const PasswordPrompt* prompt = minecraft->getPasswordPrompt();
    if (isAsking() || (prompt && prompt->isCounting())) {
        waitTime = getTimeS();
        return;
    }
    if (state.stage <= Stage::CheckingPassword && getTimeS() - waitTime > Loading::ConnectTimeout) {
        ServerJoin::leave(*minecraft);
        leaveFor(new DisconnectionScreen(I18n::get("disconnectionScreen.cantConnect")));
    } else if (state.stage == Stage::ReceivingWorld) {
        watchChunks();
    }
}

void ProgressScreen::watchChunks() {
    const double now = getTimeS();
    if (state.done != lastChunks) {
        lastChunks = state.done;
        lastChunkTime = now;
    } else if (now - lastChunkTime > Loading::ChunkStallTimeout) {
        leaveFor(nullptr);
    }
}

void ProgressScreen::render(int xm, int ym, float a) {
    refresh();
    if (isAsking())
        renderBackdrop();
    else
        MessageScreen::render(xm, ym, a);
    // Nothing here needs more frames, and the world may be built in another thread
    sleepMs(30);
}
