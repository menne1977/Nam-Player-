#include "../audioeffectx.h"
namespace aw_Focus
{
#include "../../../ThirdParty/Airwindows/Focus/Focus.h"
#include "../../../ThirdParty/Airwindows/Focus/Focus.cpp"
#include "../../../ThirdParty/Airwindows/Focus/FocusProc.cpp"
}
AudioEffect* aw_make_Focus (void* cb) { return aw_Focus::createEffectInstance ((audioMasterCallback) cb); }
