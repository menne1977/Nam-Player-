#include "../audioeffectx.h"
namespace aw_Lowpass2
{
#include "../../../ThirdParty/Airwindows/Lowpass2/Lowpass2.h"
#include "../../../ThirdParty/Airwindows/Lowpass2/Lowpass2.cpp"
#include "../../../ThirdParty/Airwindows/Lowpass2/Lowpass2Proc.cpp"
}
AudioEffect* aw_make_Lowpass2 (void* cb) { return aw_Lowpass2::createEffectInstance ((audioMasterCallback) cb); }
