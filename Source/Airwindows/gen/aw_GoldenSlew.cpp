#include "../audioeffectx.h"
namespace aw_GoldenSlew
{
#include "../../../ThirdParty/Airwindows/GoldenSlew/GoldenSlew.h"
#include "../../../ThirdParty/Airwindows/GoldenSlew/GoldenSlew.cpp"
#include "../../../ThirdParty/Airwindows/GoldenSlew/GoldenSlewProc.cpp"
}
AudioEffect* aw_make_GoldenSlew (void* cb) { return aw_GoldenSlew::createEffectInstance ((audioMasterCallback) cb); }
