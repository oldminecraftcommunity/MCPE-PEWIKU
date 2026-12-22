#ifndef NET_MINECRAFT_WORLD_ENTITY_AI_CONTROL__BodyControl_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI_CONTROL__BodyControl_H__

//package net.minecraft.world.entity.ai.control;

class Mob;

// Turns the body after the walk, or after the head when the mob stands still
class BodyControl
{
public:
	BodyControl(Mob* mob);

	void clientTick();

private:
	Mob* mob;
	int timeStill;
	float lastHeadY;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI_CONTROL__BodyControl_H__*/
