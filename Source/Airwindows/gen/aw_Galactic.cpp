#include "../audioeffectx.h"
namespace aw_Galactic
{
#include "../../../ThirdParty/Airwindows/Galactic/Galactic.h"
#include "../../../ThirdParty/Airwindows/Galactic/Galactic.cpp"
#include "../../../ThirdParty/Airwindows/Galactic/GalacticProc.cpp"
}
AudioEffect* aw_make_Galactic (void* cb) { return aw_Galactic::createEffectInstance ((audioMasterCallback) cb); }
