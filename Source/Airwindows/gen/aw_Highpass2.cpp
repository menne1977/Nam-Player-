#include "../audioeffectx.h"
namespace aw_Highpass2
{
#include "../../../ThirdParty/Airwindows/Highpass2/Highpass2.h"
#include "../../../ThirdParty/Airwindows/Highpass2/Highpass2.cpp"
#include "../../../ThirdParty/Airwindows/Highpass2/Highpass2Proc.cpp"
}
AudioEffect* aw_make_Highpass2 (void* cb) { return aw_Highpass2::createEffectInstance ((audioMasterCallback) cb); }
