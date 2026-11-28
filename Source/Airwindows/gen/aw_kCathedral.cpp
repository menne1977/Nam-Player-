#include "../audioeffectx.h"
namespace aw_kCathedral
{
#include "../../../ThirdParty/Airwindows/kCathedral/kCathedral.h"
#include "../../../ThirdParty/Airwindows/kCathedral/kCathedral.cpp"
#include "../../../ThirdParty/Airwindows/kCathedral/kCathedralProc.cpp"
}
AudioEffect* aw_make_kCathedral (void* cb) { return aw_kCathedral::createEffectInstance ((audioMasterCallback) cb); }
