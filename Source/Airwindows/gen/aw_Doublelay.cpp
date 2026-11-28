#include "../audioeffectx.h"
namespace aw_Doublelay
{
#include "../../../ThirdParty/Airwindows/Doublelay/Doublelay.h"
#include "../../../ThirdParty/Airwindows/Doublelay/Doublelay.cpp"
#include "../../../ThirdParty/Airwindows/Doublelay/DoublelayProc.cpp"
}
AudioEffect* aw_make_Doublelay (void* cb) { return aw_Doublelay::createEffectInstance ((audioMasterCallback) cb); }
