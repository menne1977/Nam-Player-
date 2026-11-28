#include "../audioeffectx.h"
namespace aw_Parametric
{
#include "../../../ThirdParty/Airwindows/Parametric/Parametric.h"
#include "../../../ThirdParty/Airwindows/Parametric/Parametric.cpp"
#include "../../../ThirdParty/Airwindows/Parametric/ParametricProc.cpp"
}
AudioEffect* aw_make_Parametric (void* cb) { return aw_Parametric::createEffectInstance ((audioMasterCallback) cb); }
