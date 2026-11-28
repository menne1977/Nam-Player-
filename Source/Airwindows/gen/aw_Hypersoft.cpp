#include "../audioeffectx.h"
namespace aw_Hypersoft
{
#include "../../../ThirdParty/Airwindows/Hypersoft/Hypersoft.h"
#include "../../../ThirdParty/Airwindows/Hypersoft/Hypersoft.cpp"
#include "../../../ThirdParty/Airwindows/Hypersoft/HypersoftProc.cpp"
}
AudioEffect* aw_make_Hypersoft (void* cb) { return aw_Hypersoft::createEffectInstance ((audioMasterCallback) cb); }
