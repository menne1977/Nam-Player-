#include "../audioeffectx.h"
namespace aw_CrunchyGrooveWear
{
#include "../../../ThirdParty/Airwindows/CrunchyGrooveWear/CrunchyGrooveWear.h"
#include "../../../ThirdParty/Airwindows/CrunchyGrooveWear/CrunchyGrooveWear.cpp"
#include "../../../ThirdParty/Airwindows/CrunchyGrooveWear/CrunchyGrooveWearProc.cpp"
}
AudioEffect* aw_make_CrunchyGrooveWear (void* cb) { return aw_CrunchyGrooveWear::createEffectInstance ((audioMasterCallback) cb); }
