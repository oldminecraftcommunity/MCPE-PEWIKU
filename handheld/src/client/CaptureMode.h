#ifndef NET_MINECRAFT_CLIENT__CaptureMode_H__
#define NET_MINECRAFT_CLIENT__CaptureMode_H__

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <iosfwd>
#include <string>
#include <vector>

class Entity;
class Level;
class Minecraft;
class Options;

// Renders fixed camera shots of a newly generated world to PNG files and quits, so that renderer
// changes can be compared on identical frames. It is off unless the environment variable
// PEWIKU_CAPTURE names a spec file; the PNG files and capture.log go to the folder of that file.
// Spec lines (# starts a comment):
//
//   ui NAME [ACTION]...         do the actions in the main menu and save NAME.png
//   uiworld NAME [ACTION]...    the same in the world "_capture", starting without a screen
// Actions, 150 ms each; coordinates are window pixels:
//   click X Y   rclick X Y   down X Y   up X Y   move X Y   drag X1 Y1 X2 Y2   scroll N   key CODE   type TEXT
//   wait MS     shot NAME   (saves one more picture)
// They change options and worlds as a player would, so run them in a copy of the game.
//   seed 12345                  world seed; the creative world "_capture" is made anew each run
//   view 1                      render distance option, 0 (far) to 3 (tiny); 1 is the default
//   survey                      also write survey.csv: x, z, heightmap and top tile of every column
//   untextured                  replace the terrain atlas with white, so blocks show only their
//                               vertex colours: tint, face shading, light and ambient occlusion
//   still                       turn the animated textures option off: water keeps its atlas
//                               picture and the clouds don't move
//   fill X1 Y1 Z1 X2 Y2 Z2 TILE [DATA]
//                               set every block of the box between the two corners to tile id TILE
//                               (0 is air) once the world is ready, before the survey and the shots
//   time TICKS                  make the world a survival one and stop its day at this time: noon is at 4800 of
//                               19200, midnight at 14400, and each 19200 more turn the phase of the moon.
//                               Without this line the world is creative, and it is noon there
//   option KEY VALUE            set an option as options.txt does; the others have their usual values
//   hold ID                     the player holds this item or block
//   bench FRAMES                draw every shot this many times and write to the log how many ms a frame takes:
//                               the median and what nine of ten frames fit into
//   mob TYPE X Y Z YAW          a mob (see MobTypes) that stands there in every shot
//   drop ID X Y Z               an item or a block that lies there in every shot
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
    struct Fill {
        int x1, y1, z1;
        int x2, y2, z2;
        int tile, data;
    };
    struct Figure {
        bool isDrop;
        int id;
        float x, y, z, yaw;
    };
    enum State { Starting, Ui, Generating, Holding, Freezing, Finished };

    CaptureMode();
    bool load(const std::string& specPath);
    void log(const char* format, ...);

    void startWorld(Minecraft& mc);
    void setShotOptions(Options& options);
    void stopDay(Level& level);
    void applyFills(Minecraft& mc);
    void giveItem(Minecraft& mc);
    void whitenTerrain(Minecraft& mc);
    void writeSurvey(Minecraft& mc);
    void beginShot(Minecraft& mc);
    void addFigures(Minecraft& mc);
    // Returns the eye height it placed the camera at
    float placeCamera(Minecraft& mc);
    void measureFrame();
    void finish(Minecraft& mc);

    std::string _dir;
    FILE* _log;

    long _seed;
    int _viewDistance;
    bool _survey;
    bool _untextured;
    bool _still;
    int _time;                         // negative when the spec sets none
    std::vector<std::string> _options; // keys and values by turns
    int _heldItem;
    int _benchFrames;
    std::vector<double> _frameTimes; // ms, of the shot
    std::chrono::steady_clock::time_point _frameStart;
    std::vector<Fill> _fills;
    std::vector<Figure> _figures;
    std::vector<int> _figureIds; // of the entities in the world
    std::vector<Shot> _shots;

    struct Action {
        std::string kind, text;
        int args[4];
    };
    bool loadActions(std::istream& words);
    void doAction(Minecraft& mc, const Action& action);
    void saveScreen(Minecraft& mc, const std::string& name);

    std::vector<Action> _actions;
    size_t _action;
    int64_t _nextActionTime;
    std::string _uiName; // empty when the spec has camera shots
    bool _uiInWorld;
    State _state;
    size_t _shot;
    long _holdUntil;
    int _framesLeft;
};

#endif /*NET_MINECRAFT_CLIENT__CaptureMode_H__*/
