#ifndef NET_MINECRAFT_CLIENT_RENDERER__LightTexture_H__
#define NET_MINECRAFT_CLIENT_RENDERER__LightTexture_H__

#include "gles.h"
#include "LightColors.h"
#include "../../world/level/CellLight.h"

class Level;

// The colour that the light of a cell has at this time of day. Vertices and cells keep only the light
// itself, so dusk and dawn rebuild no chunks.
class LightTexture
{
public:
	typedef LightColors::Color Color;
	// A light level in the coordinates of a vertex
	static const int UnitsPerLevel = 256;

	// For the frame. gamma: the Brightness option
	static void update(Level* level, float gamma, float a);
	static void onGraphicsReset();

	static const Color& getColor(const CellLight& light);
	static void setGlColor(const CellLight& light);

	// While this is on, what is drawn takes the light of its vertices
	static void enable();
	// Two shorts in the bound buffer, the light of the blocks and that of the sky
	static void setPointer(GLsizei stride, const GLvoid* pointer);
	static void disable();

private:
	static const int Levels = LightColors::Levels;

	static LightColors colors;
	static GLuint id;
	static bool isChanged;
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER__LightTexture_H__*/
