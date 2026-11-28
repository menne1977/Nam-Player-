#include "../audioeffectx.h"
namespace aw_Drive
{
#include "../../../ThirdParty/Airwindows/Drive/Drive.h"
#include "../../../ThirdParty/Airwindows/Drive/Drive.cpp"
#include "../../../ThirdParty/Airwindows/Drive/DriveProc.cpp"
}
AudioEffect* aw_make_Drive (void* cb) { return aw_Drive::createEffectInstance ((audioMasterCallback) cb); }
