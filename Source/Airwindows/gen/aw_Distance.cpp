#include "../audioeffectx.h"
namespace aw_Distance
{
#include "../../../ThirdParty/Airwindows/Distance/Distance.h"
#include "../../../ThirdParty/Airwindows/Distance/Distance.cpp"
#include "../../../ThirdParty/Airwindows/Distance/DistanceProc.cpp"
}
AudioEffect* aw_make_Distance (void* cb) { return aw_Distance::createEffectInstance ((audioMasterCallback) cb); }
