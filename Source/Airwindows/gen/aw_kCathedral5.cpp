#include "../audioeffectx.h"
namespace aw_kCathedral5
{
#include "../../../ThirdParty/Airwindows/kCathedral5/kCathedral5.h"
#include "../../../ThirdParty/Airwindows/kCathedral5/kCathedral5.cpp"
#include "../../../ThirdParty/Airwindows/kCathedral5/kCathedral5Proc.cpp"
}
AudioEffect* aw_make_kCathedral5 (void* cb) { return aw_kCathedral5::createEffectInstance ((audioMasterCallback) cb); }
