#ifndef NET_MINECRAFT_CLIENT_PLAYER_INPUT_TOUCHSCREEN_TouchInputHolder_H__
#define NET_MINECRAFT_CLIENT_PLAYER_INPUT_TOUCHSCREEN_TouchInputHolder_H__

#include "../IInputHolder.h"
#include "TouchControlsInput.h"

#include "../ITurnInput.h"
#include "../../../Minecraft.h"
#include "../../../gui/Gui.h"
#include "../../../../platform/input/Multitouch.h"
#include "../../../../platform/time.h"

#include "../../../../world/entity/player/Player.h"
#include "../../../../world/entity/player/Inventory.h"

//
// Implementation for unified [Turn & Build Input]
//
class UnifiedTurnBuild : public ITurnInput, public IBuildInput
{
public:
    static constexpr int MODE_OFFSET = 1;
    static constexpr int MODE_DELTA = 2;

    UnifiedTurnBuild(
        int turnMode, float maxMovementDelta, float sensitivity, IInputHolder* holder, Minecraft* minecraft,
        const TouchControls& controls
    )
        : mode(turnMode), _holder(holder), minecraft(minecraft), controls(controls), _maxMovement(maxMovementDelta) {
        setSensitivity(sensitivity);
        //((ITurnInput*)this)->onConfigChanged(createConfig(minecraft));
        onConfigChanged(createConfig(minecraft));

        _lastBuildDownTime = _startTurnTime = getTimeS();
    }

    void setSensitivity(float sensitivity) { _sensitivity = sensitivity; }

    void onConfigChanged(const Config&) override {
        hotbarArea = minecraft->gui.hotbar.getTouchArea(minecraft->options.isLeftHanded ? 1 : -1);
    }

    // Not for the controls or the hotbar
    bool isForCamera(int finger, int x, int y) const {
        return IntRectangle(0, 0, minecraft->width, minecraft->height).contains(x, y) && !hotbarArea.contains(x, y) &&
               !controls.isHeldBy(finger) && !controls.isAt(x, y);
    }

    float calcNewAlpha(float current, float wanted) {
        if (wanted > current) return Mth::clamp(current + 0.02f, 0.0f, wanted);
        if (wanted < current) return Mth::clamp(current - 0.04f, wanted, 1.0f);
        return current;
    }

    //
    // Implementation for the ITurnInput part
    //
    TurnDelta getTurnDelta() override {
        float dx = 0, dy = 0;
        const double now = getTimeS();

        float cx = 0;
        float cy = 0;
        bool isActive = false;

        const int* pointerIds;
        bool wasFirstMovement = false;
        int pointerCount = Multitouch::getActivePointerIds(&pointerIds);
        for (int i = 0; i < pointerCount; ++i) {
            int p = pointerIds[i];
            int x = Multitouch::getX(p);
            int y = Multitouch::getY(p);

            if (isForCamera(p, x, y)) {
                isActive = true;
                cx = (float)x * 0.5f;
                cy = (float)y * -0.5f;
                wasFirstMovement = Multitouch::wasFirstMovement(p);
                break;
            }
        }
        if (isActive && !wasActive) {
            _startTurnTime = now;
            _totalMoveDelta = 0;
            bool isInMovement = _lastPlayer ? getSpeedSquared(_lastPlayer) > 0.01f /*.25f*/ : false;
            //state = isInMovement? State_Turn : State_Deciding;
            state = State_Deciding;
            _canDestroy = !isInMovement;
            _forceCanUse = false;
            if (!_canDestroy && (_lastPlayer && _lastPlayer->canUseCarriedItemWhileMoving())) {
                _forceCanUse = true;
                _canDestroy = true;
            }
            _sentFirstRemove = false;
        } else if (wasActive && !isActive) {
            _sentFirstRemove = false;
            state = State_None;
            //_inBuild = false;
        }

        if (MODE_DELTA == mode && (wasActive || isActive)) {
            //          const float dt = getDeltaTime();
            //          const float MaxTurnX = 100.0f;
            //          const float MaxTurnY = 100.0f;
            const float DeadZone = 0; //0.25f * dt;//0.02f;

            if (!wasActive) {
                cxO = cx;
                cyO = cy;
            }
            if (isActive) {
                dx = _sensitivity * linearTransform(cx - cxO, DeadZone); // * MaxTurnX;
                dy = _sensitivity * linearTransform(cy - cyO, DeadZone); // * MaxTurnY;

                float moveDelta = (Mth::abs(dx) + Mth::abs(dy));

                if (moveDelta > _maxMovement) {
                    dx = 0;
                    dy = 0;
                    moveDelta = 0;
                }
                _totalMoveDelta += moveDelta;

                if (state == State_Deciding && _totalMoveDelta >= MaxBuildMovement /* && !_forceCanUse*/)
                    state = State_Turn;

                // If a certain time has passed since we pressed button; check if
                // we've moved enough to prevent removal state to become activated
                const float since = static_cast<float>(now - _startTurnTime);
                if (state == State_Deciding && (since >= (0.001f * RemovalMilliseconds))) {
                    bool isInMovement = _lastPlayer ? getSpeedSquared(_lastPlayer) > 0.01f /*.25f*/ : false;
                    if (!_forceCanUse && (_totalMoveDelta > 20.0f || isInMovement)) {
                        state = State_Turn;
                    } else {
                        state = State_Destroy;
                        _canDestroy = true;
                    }
                }

                // Removing the pointer ketchup-effect that's built into some devices
                if (wasFirstMovement) {
                    dx = dy = 0;
                }

                cxO = cx;
                cyO = cy;
            }
        } else {
            // Wasn't active, and isn't active!
            state = State_None;
        }

        updateFeedbackProgressAlpha(now);

        wasActive = isActive;
        return TurnDelta(dx, -dy);
    }

    void updateFeedbackProgressAlpha(double now) {
        const float MinAlphaValue = -0.05f;
        if (_canDestroy) {
            // Hack to test out fading in feedback circle
            const float since = static_cast<float>(now - _startTurnTime);
            if (state == State_Deciding) {
                const float wantedAlpha = since / (0.001f * RemovalMilliseconds);
                _holder->alpha = wantedAlpha * wantedAlpha;
            } else {
                if (state == State_Destroy) {
                    _holder->alpha = calcNewAlpha(_holder->alpha, 1);
                } else if (state == State_Turn || state == State_None) {
                    _holder->alpha = calcNewAlpha(_holder->alpha, 0);
                }
            }
        } else {
            _holder->alpha = MinAlphaValue;
        }
    }

    int mode;

    static float getSpeedSquared(Entity* m) {
        const float xd = m->x - m->xo;
        const float yd = m->y - m->yo;
        const float zd = m->z - m->zo;
        const float speedSquared = xd * xd + yd * yd + zd * zd;
        return speedSquared;
    }

    //
    // Implementation for the IBuildInput part
    //
    bool tickBuild(Player* player, BuildActionIntention* bai) override {
        _lastPlayer = player;

        if (state == State_Destroy) {
            if (!_sentFirstRemove) {
                *bai = BuildActionIntention(
                    (_forceCanUse ? 0 : BuildActionIntention::BAI_FIRSTREMOVE) | BuildActionIntention::BAI_INTERACT
                );
                _sentFirstRemove = true;
            } else {
                *bai = BuildActionIntention(
                    (_forceCanUse ? 0 : BuildActionIntention::BAI_REMOVE) | BuildActionIntention::BAI_INTERACT
                );
            }
            return true;
        }

        // Rewind the queue, in case someone has used it up before
        Multitouch::rewind();
        const double now = getTimeS();
        allowPicking = false;
        bool handled = false;

        while (Multitouch::next()) {
            MouseAction& m = Multitouch::getEvent();
            if (m.action == MouseAction::ACTION_MOVE) continue;

            if (!isForCamera(m.pointerId, m.x, m.y)) continue;

            allowPicking = true;

            if (_totalMoveDelta <= MaxBuildMovement && (m.data == MouseAction::DATA_UP && !handled)) {
                const float since = static_cast<float>(now - _lastBuildDownTime);
                if (state <= State_Deciding) {
                    if (since >= 0.0f && since < 0.25f) {
                        // We've pressed and released in haste; Let's build!
                        *bai = BuildActionIntention(BuildActionIntention::BAI_BUILD | BuildActionIntention::BAI_ATTACK);
                        handled = true;
                    }
                }
                state = State_None;
            } else if (m.data == MouseAction::DATA_DOWN) {
                _lastBuildDownTime = now;
                _buildMovement = 0;
                state = State_Deciding;
            }
        }
        return handled;
    }

    bool allowPicking = false;
private:
    IInputHolder* _holder;
    Minecraft* minecraft;
    const TouchControls& controls;
    IntRectangle hotbarArea;

    // Turn
    float cxO = 0, cyO = 0;
    bool wasActive = false;

    double _startTurnTime;
    float _totalMoveDelta = 0;
    float _maxMovement;
    float _sensitivity;

    Player* _lastPlayer = nullptr;

    // Build
    double _lastBuildDownTime;
    float _buildMovement = 0;
    bool _sentFirstRemove = false;
    bool _canDestroy = false;
    bool _forceCanUse = false;

    int state = State_None;
    static constexpr int State_None = 0;
    static constexpr int State_Deciding = 1;
    static constexpr int State_Turn = 2;
    static constexpr int State_Destroy = 3;
    static constexpr int State_Build = 4; // Will never happen

    static constexpr int MaxBuildMovement = 20;
    static constexpr int RemovalMilliseconds = 400;
};

#if defined(_MSC_VER)
#pragma warning(disable : 4355) // 'this' pointer in initialization list which is perfectly legal
#endif

class TouchInputHolder : public IInputHolder
{
public:
    TouchInputHolder(Minecraft* mc, Options* options)
        : _move(mc, options),
          _turnBuild(UnifiedTurnBuild::MODE_DELTA, (float)MovementLimit, 1, this, mc, _move.getControls()) {
        onConfigChanged(createConfig(mc));
    }
    ~TouchInputHolder() override = default;

    void onConfigChanged(const Config& c) override {
        _move.onConfigChanged(c);
        _turnBuild.setSensitivity(c.options->isJoyTouchArea ? 1.8f : 1.0f);
        ((ITurnInput*)&_turnBuild)->onConfigChanged(c);
    }

    bool allowPicking() override {
        const int* pointerIds;
        int pointerCount = Multitouch::getActivePointerIds(&pointerIds);
        for (int i = 0; i < pointerCount; ++i) {
            int p = pointerIds[i];
            const int x = Multitouch::getX(p);
            const int y = Multitouch::getY(p);

            if (_turnBuild.isForCamera(p, x, y)) {
                mousex = (float)x;
                mousey = (float)y;
                return true;
            }
        }

        return false;
        // return _turnBuild.allowPicking;
    }

    IMoveInput* getMoveInput() override { return &_move; }
    ITurnInput* getTurnInput() override { return &_turnBuild; }
    IBuildInput* getBuildInput() override { return &_turnBuild; }

private:
    TouchControlsInput _move;
    UnifiedTurnBuild _turnBuild;

    static constexpr int MovementLimit = 200; // per update
};

#endif /*NET_MINECRAFT_CLIENT_PLAYER_INPUT_TOUCHSCREEN_TouchInputHolder_H__*/
