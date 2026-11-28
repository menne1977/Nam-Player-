#include "../audioeffectx.h"
namespace aw_Biquad2
{
#include "../../../ThirdParty/Airwindows/Biquad2/Biquad2.h"
#include "../../../ThirdParty/Airwindows/Biquad2/Biquad2.cpp"
#include "../../../ThirdParty/Airwindows/Biquad2/Biquad2Proc.cpp"
}
AudioEffect* aw_make_Biquad2 (void* cb) { return aw_Biquad2::createEffectInstance ((audioMasterCallback) cb); }
