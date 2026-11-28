#include "../audioeffectx.h"
namespace aw_Cabs2
{
#include "../../../ThirdParty/Airwindows/Cabs2/Cabs2.h"
#include "../../../ThirdParty/Airwindows/Cabs2/Cabs2.cpp"
#include "../../../ThirdParty/Airwindows/Cabs2/Cabs2Proc.cpp"
}
AudioEffect* aw_make_Cabs2 (void* cb) { return aw_Cabs2::createEffectInstance ((audioMasterCallback) cb); }
