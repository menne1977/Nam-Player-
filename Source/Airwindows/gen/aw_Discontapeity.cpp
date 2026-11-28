#include "../audioeffectx.h"
namespace aw_Discontapeity
{
#include "../../../ThirdParty/Airwindows/Discontapeity/Discontapeity.h"
#include "../../../ThirdParty/Airwindows/Discontapeity/Discontapeity.cpp"
#include "../../../ThirdParty/Airwindows/Discontapeity/DiscontapeityProc.cpp"
}
AudioEffect* aw_make_Discontapeity (void* cb) { return aw_Discontapeity::createEffectInstance ((audioMasterCallback) cb); }
