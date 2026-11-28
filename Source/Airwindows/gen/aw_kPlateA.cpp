#include "../audioeffectx.h"
namespace aw_kPlateA
{
#include "../../../ThirdParty/Airwindows/kPlateA/kPlateA.h"
#include "../../../ThirdParty/Airwindows/kPlateA/kPlateA.cpp"
#include "../../../ThirdParty/Airwindows/kPlateA/kPlateAProc.cpp"
}
AudioEffect* aw_make_kPlateA (void* cb) { return aw_kPlateA::createEffectInstance ((audioMasterCallback) cb); }
