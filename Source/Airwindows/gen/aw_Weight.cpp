#include "../audioeffectx.h"
namespace aw_Weight
{
#include "../../../ThirdParty/Airwindows/Weight/Weight.h"
#include "../../../ThirdParty/Airwindows/Weight/Weight.cpp"
#include "../../../ThirdParty/Airwindows/Weight/WeightProc.cpp"
}
AudioEffect* aw_make_Weight (void* cb) { return aw_Weight::createEffectInstance ((audioMasterCallback) cb); }
