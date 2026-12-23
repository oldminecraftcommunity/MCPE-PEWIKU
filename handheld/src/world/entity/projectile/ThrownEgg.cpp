#include "ThrownEgg.h"

#include "../MobFactory.h"
#include "../animal/Chicken.h"
#include "../../level/Level.h"
#include "../../phys/HitResult.h"

void ThrownEgg::onHit(const HitResult& res) {
    if (Entity* entity = res.getEntity(*level)) bump(entity);

    if (!level->isClientSide && sharedRandom.nextInt(8) == 0) {
        int count = 1;
        if (sharedRandom.nextInt(32) == 0) count = 4;
        for (int i = 0; i < count; i++) {
            Chicken* chicken = (Chicken*)MobFactory::CreateMob(MobTypes::Chicken, level);
            chicken->setAge(-20 * 60 * 20);
            chicken->moveTo(x, y, z, yRot, 0);
            level->addEntity(chicken);
        }
    }

    for (int i = 0; i < 6; i++)
        level->addParticle(PARTICLETYPE(snowballpoof), x, y, z, 0, 0, 0);

    if (!level->isClientSide) remove();
}
