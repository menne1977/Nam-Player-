#include "../audioeffectx.h"
namespace aw_Sweeten
{
#include "../../../ThirdParty/Airwindows/Sweeten/Sweeten.h"
#include "../../../ThirdParty/Airwindows/Sweeten/Sweeten.cpp"
#include "../../../ThirdParty/Airwindows/Sweeten/SweetenProc.cpp"
}
AudioEffect* aw_make_Sweeten (void* cb) { return aw_Sweeten::createEffectInstance ((audioMasterCallback) cb); }
