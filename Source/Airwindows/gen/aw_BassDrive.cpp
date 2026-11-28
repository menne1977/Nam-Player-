#include "../audioeffectx.h"
namespace aw_BassDrive
{
#include "../../../ThirdParty/Airwindows/BassDrive/BassDrive.h"
#include "../../../ThirdParty/Airwindows/BassDrive/BassDrive.cpp"
#include "../../../ThirdParty/Airwindows/BassDrive/BassDriveProc.cpp"
}
AudioEffect* aw_make_BassDrive (void* cb) { return aw_BassDrive::createEffectInstance ((audioMasterCallback) cb); }
