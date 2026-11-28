#include "../audioeffectx.h"
namespace aw_Distortion
{
#include "../../../ThirdParty/Airwindows/Distortion/Distortion.h"
#include "../../../ThirdParty/Airwindows/Distortion/Distortion.cpp"
#include "../../../ThirdParty/Airwindows/Distortion/DistortionProc.cpp"
}
AudioEffect* aw_make_Distortion (void* cb) { return aw_Distortion::createEffectInstance ((audioMasterCallback) cb); }
