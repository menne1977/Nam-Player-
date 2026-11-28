#include "../audioeffectx.h"
namespace aw_kCathedral3
{
#include "../../../ThirdParty/Airwindows/kCathedral3/kCathedral3.h"
#include "../../../ThirdParty/Airwindows/kCathedral3/kCathedral3.cpp"
#include "../../../ThirdParty/Airwindows/kCathedral3/kCathedral3Proc.cpp"
}
AudioEffect* aw_make_kCathedral3 (void* cb) { return aw_kCathedral3::createEffectInstance ((audioMasterCallback) cb); }
