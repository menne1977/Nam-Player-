#include "../audioeffectx.h"
namespace aw_kPlateB
{
#include "../../../ThirdParty/Airwindows/kPlateB/kPlateB.h"
#include "../../../ThirdParty/Airwindows/kPlateB/kPlateB.cpp"
#include "../../../ThirdParty/Airwindows/kPlateB/kPlateBProc.cpp"
}
AudioEffect* aw_make_kPlateB (void* cb) { return aw_kPlateB::createEffectInstance ((audioMasterCallback) cb); }
