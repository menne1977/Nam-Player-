#include "../audioeffectx.h"
namespace aw_BrightAmbience3
{
#include "../../../ThirdParty/Airwindows/BrightAmbience3/BrightAmbience3.h"
#include "../../../ThirdParty/Airwindows/BrightAmbience3/BrightAmbience3.cpp"
#include "../../../ThirdParty/Airwindows/BrightAmbience3/BrightAmbience3Proc.cpp"
}
AudioEffect* aw_make_BrightAmbience3 (void* cb) { return aw_BrightAmbience3::createEffectInstance ((audioMasterCallback) cb); }
