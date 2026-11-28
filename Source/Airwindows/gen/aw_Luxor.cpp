#include "../audioeffectx.h"
namespace aw_Luxor
{
#include "../../../ThirdParty/Airwindows/Luxor/Luxor.h"
#include "../../../ThirdParty/Airwindows/Luxor/Luxor.cpp"
#include "../../../ThirdParty/Airwindows/Luxor/LuxorProc.cpp"
}
AudioEffect* aw_make_Luxor (void* cb) { return aw_Luxor::createEffectInstance ((audioMasterCallback) cb); }
