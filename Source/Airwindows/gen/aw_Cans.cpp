#include "../audioeffectx.h"
namespace aw_Cans
{
#include "../../../ThirdParty/Airwindows/Cans/Cans.h"
#include "../../../ThirdParty/Airwindows/Cans/Cans.cpp"
#include "../../../ThirdParty/Airwindows/Cans/CansProc.cpp"
}
AudioEffect* aw_make_Cans (void* cb) { return aw_Cans::createEffectInstance ((audioMasterCallback) cb); }
