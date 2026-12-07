#include "CaptureMode.h"

#include <cstdarg>
#include <cstdlib>
#include <fstream>
#include <sstream>

#include "Minecraft.h"
#include "gui/screens/ProgressScreen.h"
#include "player/LocalPlayer.h"
#include "renderer/GameRenderer.h"
#include "renderer/gles.h"
#include "../AppPlatform.h"
#include "../util/Mth.h"
#include "../world/Pos.h"
#include "../world/level/Level.h"
#include "../world/level/LevelConstants.h"
#include "../world/level/LevelSettings.h"
#include "../world/level/storage/LevelStorageSource.h"

namespace {
	const char* const WorldId = "_capture";
	// Game ticks spent at each camera position before its shot: the chunks in view get rebuilt and
	// the fog brightness, which GameRenderer::tick eases toward the light at the camera, settles
	const int HoldTicks = 60;
	// Frames rendered with the game paused; the last of them is saved
	const int FreezeFrames = 2;
	// GameRenderer::moveCameraToPlayer puts the eye this far above the y given to Entity::moveTo
	const float EyeHeight = 1.62f;
}

CaptureMode::CaptureMode()
:	_log(NULL),
	_seed(0),
	_viewDistance(2),
	_survey(false),
	_state(Starting),
	_shot(0),
	_holdUntil(0),
	_framesLeft(0)
{}

CaptureMode::~CaptureMode() {
	if (_log)
		fclose(_log);
}

CaptureMode* CaptureMode::fromEnvironment() {
	const char* spec = getenv("PEWIKU_CAPTURE");
	if (!spec || !*spec)
		return NULL;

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
		if (hash != std::string::npos)
			line.erase(hash);

		std::istringstream words(line);
		std::string key;
		if (!(words >> key))
			continue;

		bool ok = true;
		if (key == "seed") {
			ok = !!(words >> _seed);
		} else if (key == "view") {
			ok = (words >> _viewDistance) && _viewDistance >= 0 && _viewDistance <= 3;
		} else if (key == "survey") {
			_survey = true;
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

void CaptureMode::log(const char* format, ...) {
	if (!_log)
		return;
	va_list args;
	va_start(args, format);
	vfprintf(_log, format, args);
	va_end(args);
	fputc('\n', _log);
	fflush(_log);
}

void CaptureMode::beforeFrame(Minecraft& mc) {
	switch (_state) {
	case Starting:
		startWorld(mc);
		_state = Generating;
		break;

	case Generating:
		// ProgressScreen closes itself when the level is ready; the player comes with the next tick
		if (mc.isLevelGenerated() && mc.player && mc.cameraTargetPlayer == mc.player && !mc.screen) {
			const Pos spawn = mc.level->getSharedSpawnPos();
			log("world ready, spawn %d %d %d", spawn.x, spawn.y, spawn.z);
			if (_survey)
				writeSurvey(mc);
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
			_framesLeft = FreezeFrames;
			_state = Freezing;
		}
		break;

	case Freezing:
		placeCamera(mc);
		mc.gameRenderer->updateAllChunks();
		break;

	case Finished:
		mc.quit();
		break;
	}
}

void CaptureMode::afterFrame(Minecraft& mc) {
	if (_state != Freezing || --_framesLeft > 0)
		return;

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
	Options& options = mc.options;
	options.viewDistance = _viewDistance;
	options.hideGui = true;			// hides the hand as well
	options.thirdPersonView = false;
	options.renderDebug = false;
	options.bobView = false;
	options.isFlying = true;		// no gravity between the frames that place the camera
	// The defaults, so that the shots don't depend on the player's settings
	options.fov = 70;
	options.fancyGraphics = true;
	options.fancySkies = true;
	options.animateTextures = true;
	options.ambientOcclusion = true;
	Minecraft::useAmbientOcclusion = true;
	// The camera is placed by code, and the window may be behind others: leave the cursor alone
	mc.mouseGrabAllowed = false;

	mc.getLevelSource()->deleteLevel(WorldId);
	mc.selectLevel(WorldId, WorldId, LevelSettings(_seed, GameType::Creative));
	mc.setScreen(new ProgressScreen());
	log("gl: %s | %s | %s", (const char*)glGetString(GL_VENDOR), (const char*)glGetString(GL_RENDERER),
		(const char*)glGetString(GL_VERSION));
	log("generating world, seed %ld, view distance %d", _seed, _viewDistance);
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

void CaptureMode::beginShot(Minecraft& mc) {
	_holdUntil = mc.level->getTime() + HoldTicks;
	_state = Holding;
	const float eyeY = placeCamera(mc);

	const Shot& shot = _shots[_shot];
	log("%s: eye %.2f %.2f %.2f, yaw %.1f, pitch %.1f", shot.name.c_str(),
		shot.x, eyeY, shot.z, shot.yaw, shot.pitch);
}

float CaptureMode::placeCamera(Minecraft& mc) {
	const Shot& shot = _shots[_shot];
	float eyeY = shot.y;
	if (shot.aboveSurface)
		eyeY += mc.level->getHeightmap(Mth::floor(shot.x), Mth::floor(shot.z));

	LocalPlayer* player = mc.player;
	player->moveTo(shot.x, eyeY - EyeHeight, shot.z, shot.yaw, shot.pitch);
	player->xd = player->yd = player->zd = 0;
	player->fallDistance = 0;
	return eyeY;
}

void CaptureMode::finish(Minecraft& mc) {
	log("done");
	_state = Finished;
	mc.quit();
}
