#include "../audioeffectx.h"
namespace aw_kCathedral2
{
#include "../../../ThirdParty/Airwindows/kCathedral2/kCathedral2.h"
#include "../../../ThirdParty/Airwindows/kCathedral2/kCathedral2.cpp"
#include "../../../ThirdParty/Airwindows/kCathedral2/kCathedral2Proc.cpp"
}
AudioEffect* aw_make_kCathedral2 (void* cb) { return aw_kCathedral2::createEffectInstance ((audioMasterCallback) cb); }
