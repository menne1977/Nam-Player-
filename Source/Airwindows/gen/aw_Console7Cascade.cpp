#include "../audioeffectx.h"
namespace aw_Console7Cascade
{
#include "../../../ThirdParty/Airwindows/Console7Cascade/Console7Cascade.h"
#include "../../../ThirdParty/Airwindows/Console7Cascade/Console7Cascade.cpp"
#include "../../../ThirdParty/Airwindows/Console7Cascade/Console7CascadeProc.cpp"
}
AudioEffect* aw_make_Console7Cascade (void* cb) { return aw_Console7Cascade::createEffectInstance ((audioMasterCallback) cb); }
