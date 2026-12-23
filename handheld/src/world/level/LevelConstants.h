#ifndef _MINECRAFT_WORLD_LEVELCONSTANTS_H_
#define _MINECRAFT_WORLD_LEVELCONSTANTS_H_

inline constexpr int LEVEL_HEIGHT = 128;
inline constexpr int CHUNK_CACHE_WIDTH = 16; // in chunks
inline constexpr int CHUNK_WIDTH = 16;       // in blocks
inline constexpr int CHUNK_DEPTH = 16;
inline constexpr int LEVEL_WIDTH = CHUNK_CACHE_WIDTH * CHUNK_WIDTH;
inline constexpr int LEVEL_DEPTH = CHUNK_CACHE_WIDTH * CHUNK_DEPTH;
inline constexpr int CHUNK_COLUMNS = CHUNK_WIDTH * CHUNK_DEPTH;
inline constexpr int CHUNK_BLOCK_COUNT = CHUNK_COLUMNS * LEVEL_HEIGHT;

#endif
