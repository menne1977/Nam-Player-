#include "../audioeffectx.h"
namespace aw_Verbity
{
#include "../../../ThirdParty/Airwindows/Verbity/Verbity.h"
#include "../../../ThirdParty/Airwindows/Verbity/Verbity.cpp"
#include "../../../ThirdParty/Airwindows/Verbity/VerbityProc.cpp"
}
AudioEffect* aw_make_Verbity (void* cb) { return aw_Verbity::createEffectInstance ((audioMasterCallback) cb); }
