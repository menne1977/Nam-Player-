#include "../audioeffectx.h"
namespace aw_Pressure5
{
#include "../../../ThirdParty/Airwindows/Pressure5/Pressure5.h"
#include "../../../ThirdParty/Airwindows/Pressure5/Pressure5.cpp"
#include "../../../ThirdParty/Airwindows/Pressure5/Pressure5Proc.cpp"
}
AudioEffect* aw_make_Pressure5 (void* cb) { return aw_Pressure5::createEffectInstance ((audioMasterCallback) cb); }
