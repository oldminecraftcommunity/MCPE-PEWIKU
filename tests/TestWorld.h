#ifndef PEWIKU_TESTS_TESTWORLD_H
#define PEWIKU_TESTS_TESTWORLD_H

#include <string>

class Level;

// The blocks, items and tables of the game, once for all the tests
void initWorldStatics();

// The loop of Minecraft::prepareLevel for a new level: every chunk with its light and no changes, then the spawn point.
void generateWorld(Level& level);

// "spawn x y z", then "x z <blocks and data hash> <light and heightmap hash>" for every chunk.
std::string worldHashes(Level& level);

#endif
