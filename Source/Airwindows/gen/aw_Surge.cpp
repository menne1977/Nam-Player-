#include "../audioeffectx.h"
namespace aw_Surge
{
#include "../../../ThirdParty/Airwindows/Surge/Surge.h"
#include "../../../ThirdParty/Airwindows/Surge/Surge.cpp"
#include "../../../ThirdParty/Airwindows/Surge/SurgeProc.cpp"
}
AudioEffect* aw_make_Surge (void* cb) { return aw_Surge::createEffectInstance ((audioMasterCallback) cb); }
