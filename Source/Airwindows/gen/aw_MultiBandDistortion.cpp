#include "../audioeffectx.h"
namespace aw_MultiBandDistortion
{
#include "../../../ThirdParty/Airwindows/MultiBandDistortion/MultiBandDistortion.h"
#include "../../../ThirdParty/Airwindows/MultiBandDistortion/MultiBandDistortion.cpp"
#include "../../../ThirdParty/Airwindows/MultiBandDistortion/MultiBandDistortionProc.cpp"
}
AudioEffect* aw_make_MultiBandDistortion (void* cb) { return aw_MultiBandDistortion::createEffectInstance ((audioMasterCallback) cb); }
