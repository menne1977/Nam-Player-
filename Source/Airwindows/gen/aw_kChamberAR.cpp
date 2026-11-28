#include "../audioeffectx.h"
namespace aw_kChamberAR
{
#include "../../../ThirdParty/Airwindows/kChamberAR/kChamberAR.h"
#include "../../../ThirdParty/Airwindows/kChamberAR/kChamberAR.cpp"
#include "../../../ThirdParty/Airwindows/kChamberAR/kChamberARProc.cpp"
}
AudioEffect* aw_make_kChamberAR (void* cb) { return aw_kChamberAR::createEffectInstance ((audioMasterCallback) cb); }
