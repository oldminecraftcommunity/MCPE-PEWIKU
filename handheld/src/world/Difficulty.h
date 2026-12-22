#ifndef NET_MINECRAFT_WORLD__Difficulty_H__
#define NET_MINECRAFT_WORLD__Difficulty_H__

//package net.minecraft.world;

class Difficulty {
public:
	static const int PEACEFUL	= 0;
	static const int EASY		= 1;
	static const int NORMAL		= 2;
	static const int HARD		= 3;
	// Pewiku only: mobs hit harder than on hard, more of them have gear, and monsters stay:
	// those of the night by day, and the hurt ones far from players
	static const int NIGHTMARE	= 4;

	// How dangerous a difficulty is, from 0 to HARD
	static int getDanger(int difficulty) { return difficulty > HARD ? HARD : difficulty; }
};

#endif /*NET_MINECRAFT_WORLD__Difficulty_H__*/
