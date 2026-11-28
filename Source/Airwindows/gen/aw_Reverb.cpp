#include "../audioeffectx.h"
namespace aw_Reverb
{
#include "../../../ThirdParty/Airwindows/Reverb/Reverb.h"
#include "../../../ThirdParty/Airwindows/Reverb/Reverb.cpp"
#include "../../../ThirdParty/Airwindows/Reverb/ReverbProc.cpp"
}
AudioEffect* aw_make_Reverb (void* cb) { return aw_Reverb::createEffectInstance ((audioMasterCallback) cb); }
