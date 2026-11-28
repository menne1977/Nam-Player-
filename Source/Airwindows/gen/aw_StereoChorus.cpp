#include "../audioeffectx.h"
namespace aw_StereoChorus
{
#include "../../../ThirdParty/Airwindows/StereoChorus/StereoChorus.h"
#include "../../../ThirdParty/Airwindows/StereoChorus/StereoChorus.cpp"
#include "../../../ThirdParty/Airwindows/StereoChorus/StereoChorusProc.cpp"
}
AudioEffect* aw_make_StereoChorus (void* cb) { return aw_StereoChorus::createEffectInstance ((audioMasterCallback) cb); }
