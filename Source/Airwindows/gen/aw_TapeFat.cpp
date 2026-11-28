#include "../audioeffectx.h"
namespace aw_TapeFat
{
#include "../../../ThirdParty/Airwindows/TapeFat/TapeFat.h"
#include "../../../ThirdParty/Airwindows/TapeFat/TapeFat.cpp"
#include "../../../ThirdParty/Airwindows/TapeFat/TapeFatProc.cpp"
}
AudioEffect* aw_make_TapeFat (void* cb) { return aw_TapeFat::createEffectInstance ((audioMasterCallback) cb); }
