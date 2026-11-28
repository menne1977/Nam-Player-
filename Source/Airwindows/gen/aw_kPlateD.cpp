#include "../audioeffectx.h"
namespace aw_kPlateD
{
#include "../../../ThirdParty/Airwindows/kPlateD/kPlateD.h"
#include "../../../ThirdParty/Airwindows/kPlateD/kPlateD.cpp"
#include "../../../ThirdParty/Airwindows/kPlateD/kPlateDProc.cpp"
}
AudioEffect* aw_make_kPlateD (void* cb) { return aw_kPlateD::createEffectInstance ((audioMasterCallback) cb); }
