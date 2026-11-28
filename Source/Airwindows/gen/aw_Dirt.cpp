#include "../audioeffectx.h"
namespace aw_Dirt
{
#include "../../../ThirdParty/Airwindows/Dirt/Dirt.h"
#include "../../../ThirdParty/Airwindows/Dirt/Dirt.cpp"
#include "../../../ThirdParty/Airwindows/Dirt/DirtProc.cpp"
}
AudioEffect* aw_make_Dirt (void* cb) { return aw_Dirt::createEffectInstance ((audioMasterCallback) cb); }
