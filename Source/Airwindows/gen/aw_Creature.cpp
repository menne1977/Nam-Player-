#include "../audioeffectx.h"
namespace aw_Creature
{
#include "../../../ThirdParty/Airwindows/Creature/Creature.h"
#include "../../../ThirdParty/Airwindows/Creature/Creature.cpp"
#include "../../../ThirdParty/Airwindows/Creature/CreatureProc.cpp"
}
AudioEffect* aw_make_Creature (void* cb) { return aw_Creature::createEffectInstance ((audioMasterCallback) cb); }
