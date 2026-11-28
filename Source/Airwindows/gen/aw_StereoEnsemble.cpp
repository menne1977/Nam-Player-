#include "../audioeffectx.h"
namespace aw_StereoEnsemble
{
#include "../../../ThirdParty/Airwindows/StereoEnsemble/StereoEnsemble.h"
#include "../../../ThirdParty/Airwindows/StereoEnsemble/StereoEnsemble.cpp"
#include "../../../ThirdParty/Airwindows/StereoEnsemble/StereoEnsembleProc.cpp"
}
AudioEffect* aw_make_StereoEnsemble (void* cb) { return aw_StereoEnsemble::createEffectInstance ((audioMasterCallback) cb); }
