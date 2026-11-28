#include "../audioeffectx.h"
namespace aw_SmoothEQ3
{
#include "../../../ThirdParty/Airwindows/SmoothEQ3/SmoothEQ3.h"
#include "../../../ThirdParty/Airwindows/SmoothEQ3/SmoothEQ3.cpp"
#include "../../../ThirdParty/Airwindows/SmoothEQ3/SmoothEQ3Proc.cpp"
}
AudioEffect* aw_make_SmoothEQ3 (void* cb) { return aw_SmoothEQ3::createEffectInstance ((audioMasterCallback) cb); }
