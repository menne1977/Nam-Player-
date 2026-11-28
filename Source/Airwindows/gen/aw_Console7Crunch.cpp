#include "../audioeffectx.h"
namespace aw_Console7Crunch
{
#include "../../../ThirdParty/Airwindows/Console7Crunch/Console7Crunch.h"
#include "../../../ThirdParty/Airwindows/Console7Crunch/Console7Crunch.cpp"
#include "../../../ThirdParty/Airwindows/Console7Crunch/Console7CrunchProc.cpp"
}
AudioEffect* aw_make_Console7Crunch (void* cb) { return aw_Console7Crunch::createEffectInstance ((audioMasterCallback) cb); }
