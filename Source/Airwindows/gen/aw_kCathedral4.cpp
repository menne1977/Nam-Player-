#include "../audioeffectx.h"
namespace aw_kCathedral4
{
#include "../../../ThirdParty/Airwindows/kCathedral4/kCathedral4.h"
#include "../../../ThirdParty/Airwindows/kCathedral4/kCathedral4.cpp"
#include "../../../ThirdParty/Airwindows/kCathedral4/kCathedral4Proc.cpp"
}
AudioEffect* aw_make_kCathedral4 (void* cb) { return aw_kCathedral4::createEffectInstance ((audioMasterCallback) cb); }
