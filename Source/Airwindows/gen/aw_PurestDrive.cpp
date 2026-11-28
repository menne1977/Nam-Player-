#include "../audioeffectx.h"
namespace aw_PurestDrive
{
#include "../../../ThirdParty/Airwindows/PurestDrive/PurestDrive.h"
#include "../../../ThirdParty/Airwindows/PurestDrive/PurestDrive.cpp"
#include "../../../ThirdParty/Airwindows/PurestDrive/PurestDriveProc.cpp"
}
AudioEffect* aw_make_PurestDrive (void* cb) { return aw_PurestDrive::createEffectInstance ((audioMasterCallback) cb); }
