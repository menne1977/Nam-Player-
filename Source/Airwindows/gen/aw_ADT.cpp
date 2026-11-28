#include "../audioeffectx.h"
namespace aw_ADT
{
#include "../../../ThirdParty/Airwindows/ADT/ADT.h"
#include "../../../ThirdParty/Airwindows/ADT/ADT.cpp"
#include "../../../ThirdParty/Airwindows/ADT/ADTProc.cpp"
}
AudioEffect* aw_make_ADT (void* cb) { return aw_ADT::createEffectInstance ((audioMasterCallback) cb); }
