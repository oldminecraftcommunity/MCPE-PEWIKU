#ifndef APP_H__
#define APP_H__

#include "AppPlatform.h"
#include "platform/log.h"

struct AppContext {
    AppPlatform* platform = nullptr;
};

class App
{
public:
    virtual ~App() = default;

    void init(AppContext& c) {
        _context = c;
        init();
        _inited = true;
    }
    bool isInited() { return _inited; }

    virtual AppPlatform* platform() { return _context.platform; }

    void onGraphicsReset(AppContext& c) {
        _context = c;
        onGraphicsReset();
    }

    virtual void audioEngineOn() {}
    virtual void audioEngineOff() {}

    virtual void destroy() {}

    virtual void loadState(void* state, int stateSize) {}
    virtual bool saveState(void** state, int* stateSize) { return false; }

    virtual void draw() {}
    virtual void update() {}; // = 0;
    virtual void setSize(int width, int height) {}

    virtual void quit() { _finished = true; }
    virtual bool wantToQuit() { return _finished; }
    virtual bool handleBack(bool isDown) { return false; }

protected:
    virtual void init() {}
    //virtual void onGraphicsLost() = 0;
    virtual void onGraphicsReset() = 0;

private:
    bool _inited = false;
    bool _finished = false;
    AppContext _context;
};

#endif //APP_H__
