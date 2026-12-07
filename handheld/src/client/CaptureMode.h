#ifndef NET_MINECRAFT_CLIENT__CaptureMode_H__
#define NET_MINECRAFT_CLIENT__CaptureMode_H__

#include <cstdio>
#include <string>
#include <vector>

class Minecraft;

// Renders fixed camera shots of a newly generated world to PNG files and quits, so that renderer
// changes can be compared on identical frames. It is off unless the environment variable
// PEWIKU_CAPTURE names a spec file; the PNG files and capture.log go to the folder of that file.
// Spec lines (# starts a comment):
//
//   seed 12345                  world seed; the creative world "_capture" is made anew each run
//   view 2                      render distance option, 0 (far) to 3 (tiny); 2 is the default
//   survey                      also write survey.csv: x, z, heightmap and top tile of every column
//   shot NAME X Y Z YAW PITCH   eye position and view angles in degrees; Y written as +N means
//                               N blocks above the heightmap at X, Z. YAW 0 looks to +Z and 90
//                               to -X; PITCH above 0 looks down
//
// Options a capture changes stay in memory: they are saved only when the options screen closes.
class CaptureMode
{
public:
	static CaptureMode* fromEnvironment();
	~CaptureMode();

	// Called around Minecraft::update(); afterFrame runs before the buffers are swapped
	void beforeFrame(Minecraft& mc);
	void afterFrame(Minecraft& mc);

private:
	struct Shot {
		std::string name;
		float x, y, z;
		float yaw, pitch;
		bool aboveSurface;
	};
	enum State { Starting, Generating, Holding, Freezing, Finished };

	CaptureMode();
	bool load(const std::string& specPath);
	void log(const char* format, ...);

	void startWorld(Minecraft& mc);
	void writeSurvey(Minecraft& mc);
	void beginShot(Minecraft& mc);
	// Returns the eye height it placed the camera at
	float placeCamera(Minecraft& mc);
	void finish(Minecraft& mc);

	std::string _dir;
	FILE* _log;

	long _seed;
	int _viewDistance;
	bool _survey;
	std::vector<Shot> _shots;

	State _state;
	size_t _shot;
	long _holdUntil;
	int _framesLeft;
};

#endif /*NET_MINECRAFT_CLIENT__CaptureMode_H__*/
