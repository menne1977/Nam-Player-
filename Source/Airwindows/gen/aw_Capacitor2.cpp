#include "../audioeffectx.h"
namespace aw_Capacitor2
{
#include "../../../ThirdParty/Airwindows/Capacitor2/Capacitor2.h"
#include "../../../ThirdParty/Airwindows/Capacitor2/Capacitor2.cpp"
#include "../../../ThirdParty/Airwindows/Capacitor2/Capacitor2Proc.cpp"
}
AudioEffect* aw_make_Capacitor2 (void* cb) { return aw_Capacitor2::createEffectInstance ((audioMasterCallback) cb); }
