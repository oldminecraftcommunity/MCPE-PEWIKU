#include "JumpControl.h"

#include "../../Mob.h"

JumpControl::JumpControl(Mob* mob) : mob(mob), _jump(false) {}

void JumpControl::jump() {
    _jump = true;
}

void JumpControl::tick() {
    mob->setJumping(_jump);
    _jump = false;
}
