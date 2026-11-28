#include "../audioeffectx.h"
namespace aw_StereoFX
{
#include "../../../ThirdParty/Airwindows/StereoFX/StereoFX.h"
#include "../../../ThirdParty/Airwindows/StereoFX/StereoFX.cpp"
#include "../../../ThirdParty/Airwindows/StereoFX/StereoFXProc.cpp"
}
AudioEffect* aw_make_StereoFX (void* cb) { return aw_StereoFX::createEffectInstance ((audioMasterCallback) cb); }
