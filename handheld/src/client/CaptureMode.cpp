#include "CaptureMode.h"

#include <algorithm>
#include <cstdarg>
#include <cstdlib>
#include <fstream>
#include <sstream>

#include "Minecraft.h"
#include "../platform/time.h"
#include "../platform/input/Keyboard.h"
#include "../platform/input/Mouse.h"
#include "../platform/input/Multitouch.h"
#include "gui/screens/ProgressScreen.h"
#include "player/LocalPlayer.h"
#include "renderer/GameRenderer.h"
#include "renderer/LightColors.h"
#include "renderer/Textures.h"
#include "renderer/gles.h"
#include "../AppPlatform.h"
#include "../util/Mth.h"
#include "../world/entity/MobFactory.h"
#include "../world/entity/item/ItemEntity.h"
#include "../world/level/Level.h"
#include "../world/level/LevelConstants.h"
#include "../world/level/LevelSettings.h"
#include "../world/level/storage/LevelStorageSource.h"
#include "../world/level/tile/FireTile.h"

namespace {
const char* const WorldId = "_capture";
// Ticks at each camera position before its shot, for the chunks in view to rebuild and the fog
// brightness to settle
const int HoldTicks = 60;
// Frames rendered with the game paused; the last of them is saved
const int FreezeFrames = 2;
// Before the measured ones
const int WarmUpFrames = 20;
// GameRenderer::moveCameraToPlayer puts the eye this far above the y given to Entity::moveTo
const float EyeHeight = 1.62f;
// Three ticks: a screen reacts to the click, then replaces itself
const int ActionMs = 150;
const int NoonTime = Level::TICKS_PER_DAY / 4;
} // namespace

CaptureMode::CaptureMode()
    : _log(nullptr),
      _seed(0),
      _viewDistance(1),
      _survey(false),
      _untextured(false),
      _still(false),
      _time(-1),
      _heldItem(0),
      _benchFrames(0),
      _action(0),
      _nextActionTime(0),
      _uiInWorld(false),
      _state(Starting),
      _shot(0),
      _holdUntil(0),
      _framesLeft(0) {}

CaptureMode::~CaptureMode() {
    if (_log) fclose(_log);
}

CaptureMode* CaptureMode::fromEnvironment() {
    const char* spec = getenv("PEWIKU_CAPTURE");
    if (!spec || !*spec) return nullptr;

    CaptureMode* capture = new CaptureMode();
    const std::string path(spec);
    const size_t slash = path.find_last_of("/\\");
    capture->_dir = (slash == std::string::npos) ? "." : path.substr(0, slash);
    capture->_log = fopen((capture->_dir + "/capture.log").c_str(), "w");
    if (!capture->load(path)) {
        // Quit on the first frame, so that a script waiting for the game doesn't hang
        capture->_state = Finished;
    }
    return capture;
}

bool CaptureMode::load(const std::string& specPath) {
    std::ifstream in(specPath.c_str());
    if (!in) {
        log("can't open %s", specPath.c_str());
        return false;
    }

    std::string line;
    for (int lineNo = 1; std::getline(in, line); ++lineNo) {
        const size_t hash = line.find('#');
        if (hash != std::string::npos) line.erase(hash);

        std::istringstream words(line);
        std::string key;
        if (!(words >> key)) continue;

        bool ok = true;
        if (key == "ui" || key == "uiworld") {
            _uiInWorld = key == "uiworld";
            _state = _uiInWorld ? Starting : Ui;
            ok = (words >> _uiName) && loadActions(words);
        } else if (key == "seed") {
            ok = !!(words >> _seed);
        } else if (key == "view") {
            ok = (words >> _viewDistance) && _viewDistance >= 0 && _viewDistance <= 3;
        } else if (key == "survey") {
            _survey = true;
        } else if (key == "untextured") {
            _untextured = true;
        } else if (key == "still") {
            _still = true;
        } else if (key == "fill") {
            Fill fill;
            ok = !!(words >> fill.x1 >> fill.y1 >> fill.z1 >> fill.x2 >> fill.y2 >> fill.z2 >> fill.tile);
            if (!(words >> fill.data)) fill.data = -1;
            if (ok) _fills.push_back(fill);
        } else if (key == "time") {
            ok = !!(words >> _time);
        } else if (key == "option") {
            std::string name, value;
            ok = !!(words >> name >> value);
            _options.insert(_options.end(), {name, value});
        } else if (key == "hold") {
            ok = !!(words >> _heldItem);
        } else if (key == "bench") {
            ok = (words >> _benchFrames) && _benchFrames > 0;
        } else if (key == "mob" || key == "drop") {
            Figure figure = {key == "drop", 0, 0, 0, 0, 0};
            ok = !!(words >> figure.id >> figure.x >> figure.y >> figure.z) && (figure.isDrop || words >> figure.yaw);
            _figures.push_back(figure);
        } else if (key == "shot") {
            Shot shot;
            std::string y;
            ok = !!(words >> shot.name >> shot.x >> y >> shot.z >> shot.yaw >> shot.pitch);
            if (ok) {
                shot.aboveSurface = (y[0] == '+');
                shot.y = (float)atof(y.c_str() + (shot.aboveSurface ? 1 : 0));
                _shots.push_back(shot);
            }
        } else {
            ok = false;
        }

        if (!ok) {
            log("%s:%d: can't read \"%s\"", specPath.c_str(), lineNo, line.c_str());
            return false;
        }
    }
    return true;
}

// The numbers that follow an action in the script
static int countNumbers(const std::string& kind) {
    if (kind == "click" || kind == "rclick" || kind == "down" || kind == "up" || kind == "move") return 2;
    if (kind == "drag") return 4;
    if (kind == "scroll" || kind == "key" || kind == "wait") return 1;
    return 0;
}

bool CaptureMode::loadActions(std::istream& words) {
    for (Action action; words >> action.kind; _actions.push_back(action)) {
        const std::string& kind = action.kind;
        const int count = countNumbers(kind);
        for (int i = 0; i < count; ++i)
            if (!(words >> action.args[i])) return false;
        if (count == 0 && ((kind != "type" && kind != "shot") || !(words >> action.text))) return false;
    }
    return true;
}

void CaptureMode::doAction(Minecraft& mc, const Action& action) {
    const int* args = action.args;
    auto press = [&](char button, char state, int x, int y) {
        Mouse::feed(button, state, (short)x, (short)y);
        if (button != MouseAction::ACTION_RIGHT) Multitouch::feed(button, state, (short)x, (short)y, 0);
        Multitouch::commit();
        mc.tickInput();
    };

    if (action.kind == "click" || action.kind == "rclick") {
        const char button = action.kind == "click" ? MouseAction::ACTION_LEFT : MouseAction::ACTION_RIGHT;
        press(button, MouseAction::DATA_DOWN, args[0], args[1]);
        press(button, MouseAction::DATA_UP, args[0], args[1]);
    } else if (action.kind == "down" || action.kind == "up") {
        const char state = action.kind == "down" ? MouseAction::DATA_DOWN : MouseAction::DATA_UP;
        press(MouseAction::ACTION_LEFT, state, args[0], args[1]);
    } else if (action.kind == "move") {
        press(MouseAction::ACTION_MOVE, 0, args[0], args[1]);
    } else if (action.kind == "drag") {
        press(MouseAction::ACTION_LEFT, MouseAction::DATA_DOWN, args[0], args[1]);
        press(MouseAction::ACTION_MOVE, 0, args[2], args[3]);
        press(MouseAction::ACTION_LEFT, MouseAction::DATA_UP, args[2], args[3]);
    } else if (action.kind == "scroll") {
        Mouse::feed(MouseAction::ACTION_WHEEL, 0, Mouse::getX(), Mouse::getY(), 0, (short)args[0]);
        mc.tickInput();
    } else if (action.kind == "key") {
        Keyboard::feed((unsigned char)args[0], KeyboardAction::KEYDOWN);
        Keyboard::feed((unsigned char)args[0], KeyboardAction::KEYUP);
        mc.tickInput();
    } else if (action.kind == "type") {
        for (char c : action.text)
            Keyboard::feedText(c);
        mc.tickInput();
    }
}

void CaptureMode::saveScreen(Minecraft& mc, const std::string& name) {
    const std::string path = _dir + "/" + name + ".png";
    mc.platform()->saveScreenshot(path, mc.width, mc.height);
    log("%s: %dx%d", path.c_str(), mc.width, mc.height);
}

void CaptureMode::log(const char* format, ...) {
    if (!_log) return;
    va_list args;
    va_start(args, format);
    vfprintf(_log, format, args);
    va_end(args);
    fputc('\n', _log);
    fflush(_log);
}

void CaptureMode::beforeFrame(Minecraft& mc) {
    switch (_state) {
    case Ui:
        if (_nextActionTime == 0) {
            mc.mouseGrabAllowed = false;
            _nextActionTime = getTimeMs() + 1000;
        }
        if (getTimeMs() >= _nextActionTime && _action < _actions.size() && _actions[_action].kind != "shot") {
            const Action& action = _actions[_action++];
            doAction(mc, action);
            _nextActionTime = getTimeMs() + (action.kind == "wait" ? action.args[0] : ActionMs);
        }
        break;

    case Starting:
        startWorld(mc);
        _state = Generating;
        break;

    case Generating:
        // ProgressScreen closes itself in a tick after the level is ready and the player is there
        if (mc.isLevelGenerated() && mc.player && mc.cameraTargetPlayer == mc.player && !mc.screen) {
            log("world ready, the player is at %.1f %.1f %.1f", mc.player->x, mc.player->y, mc.player->z);
            stopDay(*mc.level);
            applyFills(mc);
            if (_heldItem) giveItem(mc);
            if (_uiInWorld) {
                _state = Ui;
                break;
            }
            if (_untextured) whitenTerrain(mc);
            if (_survey) writeSurvey(mc);
            if (_shots.empty())
                finish(mc);
            else
                beginShot(mc);
        }
        break;

    case Holding:
        placeCamera(mc);
        mc.gameRenderer->updateAllChunks();
        if (mc.level->getTime() >= _holdUntil) {
            mc.pause = true;
            addFigures(mc);
            // The number of held ticks varies, and the fog fades a little with each
            mc.gameRenderer->settleFog();
            _framesLeft = _benchFrames > 0 ? WarmUpFrames + _benchFrames : FreezeFrames;
            _state = Freezing;
        }
        break;

    case Freezing:
        if (_benchFrames > 0) {
            glFinish();
            _frameStart = std::chrono::steady_clock::now();
        }
        placeCamera(mc);
        mc.gameRenderer->updateAllChunks();
        break;

    case Finished: mc.quit(); break;
    }
}

void CaptureMode::afterFrame(Minecraft& mc) {
    if (_state == Ui) {
        if (getTimeMs() < _nextActionTime) return;
        if (_action == _actions.size()) {
            saveScreen(mc, _uiName);
            _state = Finished;
        } else if (_actions[_action].kind == "shot") {
            saveScreen(mc, _actions[_action++].text);
        }
        return;
    }
    if (_state != Freezing) return;
    if (_benchFrames > 0) measureFrame();
    if (--_framesLeft > 0) return;

    const Shot& shot = _shots[_shot];
    if (mc.hitResult.isHit())
        log("%s: a block within reach is outlined, move the camera away from it", shot.name.c_str());
    const std::string path = _dir + "/" + shot.name + ".png";
    mc.platform()->saveScreenshot(path, mc.width, mc.height);
    log("%s: saved %dx%d", path.c_str(), mc.width, mc.height);

    mc.pause = false;
    if (++_shot < _shots.size())
        beginShot(mc);
    else
        finish(mc);
}

void CaptureMode::startWorld(Minecraft& mc) {
    // Leave the cursor alone: the camera is placed by code
    mc.mouseGrabAllowed = false;
    if (!_uiInWorld) setShotOptions(mc.options);

    mc.getLevelSource()->deleteLevel(WorldId);
    mc.selectLevel(WorldId, WorldId, LevelSettings(_seed, _time < 0 ? GameType::Creative : GameType::Survival));
    mc.setScreen(new ProgressScreen());
    log("gl: %s | %s | %s", (const char*)glGetString(GL_VENDOR), (const char*)glGetString(GL_RENDERER),
        (const char*)glGetString(GL_VERSION));
    log("generating world, seed %ld, view distance %d", _seed, _viewDistance);
}

void CaptureMode::setShotOptions(Options& options) {
    options.viewDistance = _viewDistance;
    options.hideGui = true; // hides the hand as well
    options.thirdPersonView = false;
    options.bobView = false;
    options.isFlying = true; // no gravity between the frames that place the camera
    // The defaults, so that the shots don't depend on the player's settings
    options.fov = 70;
    options.fancyGraphics = true;
    options.fancySkies = true;
    options.animateTextures = !_still;
    options.ambientOcclusion = true;
    Minecraft::useAmbientOcclusion = true;
    options.brightness = LightColors::UsualBrightness;
    options.read(_options);
}

// The sun goes by the stopped time, the phase of the moon by the running one
void CaptureMode::stopDay(Level& level) {
    const int time = _time < 0 ? NoonTime : _time;
    level.setTime(time);
    level.getLevelData()->setStopTime(time);
}

void CaptureMode::applyFills(Minecraft& mc) {
    if (_fills.empty()) return;
    Level* level = mc.level;
    const auto place = [level](const Fill& f) {
        for (int x = Mth::Min(f.x1, f.x2); x <= Mth::Max(f.x1, f.x2); ++x)
            for (int y = Mth::Min(f.y1, f.y2); y <= Mth::Max(f.y1, f.y2); ++y)
                for (int z = Mth::Min(f.z1, f.z2); z <= Mth::Max(f.z1, f.z2); ++z) {
                    if (f.data < 0)
                        level->setTile(x, y, z, f.tile);
                    else
                        level->setTileAndData(x, y, z, f.tile, f.data);
                }
    };
    for (size_t i = 0; i < _fills.size(); ++i)
        if (_fills[i].tile != Tile::fire->id) place(_fills[i]);
    // Water runs until it stands
    for (int i = 0; i < 1000 && level->tickPendingTicks(true); ++i)
        ;
    // Fire goes in afterwards, or the forced ticks would burn everything before the first shot
    for (size_t i = 0; i < _fills.size(); ++i)
        if (_fills[i].tile == Tile::fire->id) place(_fills[i]);
    // Ambient occlusion reads the light of the blocks around a face, so it has to settle first
    level->updateLights();
    log("%d fills applied", (int)_fills.size());
}

void CaptureMode::giveItem(Minecraft& mc) {
    Inventory* inventory = mc.player->inventory;
    ItemInstance item(_heldItem, 1, 0);
    // The first slot after those that the hotbar shows
    const int slot = Inventory::MAX_SELECTION_SIZE;
    inventory->replaceSlot(slot, &item);
    inventory->moveToSelectedSlot(slot, true);
}

void CaptureMode::whitenTerrain(Minecraft& mc) {
    const unsigned char white[4] = {255, 255, 255, 255};
    mc.textures->bindTerrain(mc.options.smoothing);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    log("terrain atlas replaced with white");
}

void CaptureMode::writeSurvey(Minecraft& mc) {
    const std::string path = _dir + "/survey.csv";
    FILE* out = fopen(path.c_str(), "w");
    if (!out) {
        log("can't write %s", path.c_str());
        return;
    }

    Level* level = mc.level;
    fprintf(out, "x,z,height,tile\n");
    for (int z = 0; z < LEVEL_WIDTH; ++z) {
        for (int x = 0; x < LEVEL_WIDTH; ++x) {
            // The heightmap is the y above the highest block that stops light: water and leaves count
            const int height = level->getHeightmap(x, z);
            const int tile = height > 0 ? level->getTile(x, height - 1, z) : 0;
            fprintf(out, "%d,%d,%d,%d\n", x, z, height, tile);
        }
    }
    fclose(out);
    log("%s: written", path.c_str());
}

void CaptureMode::addFigures(Minecraft& mc) {
    for (const Figure& figure : _figures) {
        Entity* entity;
        if (figure.isDrop) {
            entity = new ItemEntity(mc.level, figure.x, figure.y, figure.z, ItemInstance(figure.id, 1, 0));
            entity->moveTo(figure.x, figure.y, figure.z, 0, 0);
        } else {
            Mob* mob = MobFactory::CreateMob(figure.id, mc.level);
            if (!mob) continue;
            mob->moveTo(figure.x, figure.y, figure.z, figure.yaw, 0);
            mob->yBodyRot = mob->yBodyRotO = figure.yaw;
            entity = mob;
        }
        mc.level->addEntity(entity);
        _figureIds.push_back(entity->entityId);
    }
}

void CaptureMode::beginShot(Minecraft& mc) {
    // They would have walked away by now
    for (int id : _figureIds)
        if (Entity* entity = mc.level->getEntity(id)) entity->remove();
    _figureIds.clear();

    _holdUntil = mc.level->getTime() + HoldTicks;
    _state = Holding;
    const float eyeY = placeCamera(mc);

    const Shot& shot = _shots[_shot];
    log("%s: eye %.2f %.2f %.2f, yaw %.1f, pitch %.1f", shot.name.c_str(), shot.x, eyeY, shot.z, shot.yaw, shot.pitch);
}

float CaptureMode::placeCamera(Minecraft& mc) {
    const Shot& shot = _shots[_shot];
    float eyeY = shot.y;
    if (shot.aboveSurface) eyeY += mc.level->getHeightmap(Mth::floor(shot.x), Mth::floor(shot.z));

    LocalPlayer* player = mc.player;
    player->moveTo(shot.x, eyeY - EyeHeight, shot.z, shot.yaw, shot.pitch);
    player->xd = player->yd = player->zd = 0;
    player->fallDistance = 0;
    return eyeY;
}

void CaptureMode::measureFrame() {
    // Without the wait for the screen
    glFinish();
    const std::chrono::duration<double, std::milli> time = std::chrono::steady_clock::now() - _frameStart;
    if (_framesLeft <= _benchFrames) _frameTimes.push_back(time.count());
    if (_framesLeft > 1) return;

    std::ranges::sort(_frameTimes);
    log("%s: %.2f ms a frame, 90 %% within %.2f ms", _shots[_shot].name.c_str(), _frameTimes[_frameTimes.size() / 2],
        _frameTimes[_frameTimes.size() * 9 / 10]);
    _frameTimes.clear();
}

void CaptureMode::finish(Minecraft& mc) {
    log("done");
    _state = Finished;
    mc.quit();
}
