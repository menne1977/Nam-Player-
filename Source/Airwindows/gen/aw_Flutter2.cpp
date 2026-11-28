#include "../audioeffectx.h"
namespace aw_Flutter2
{
#include "../../../ThirdParty/Airwindows/Flutter2/Flutter2.h"
#include "../../../ThirdParty/Airwindows/Flutter2/Flutter2.cpp"
#include "../../../ThirdParty/Airwindows/Flutter2/Flutter2Proc.cpp"
}
AudioEffect* aw_make_Flutter2 (void* cb) { return aw_Flutter2::createEffectInstance ((audioMasterCallback) cb); }
