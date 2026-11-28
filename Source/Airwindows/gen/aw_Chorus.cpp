#include "../audioeffectx.h"
namespace aw_Chorus
{
#include "../../../ThirdParty/Airwindows/Chorus/Chorus.h"
#include "../../../ThirdParty/Airwindows/Chorus/Chorus.cpp"
#include "../../../ThirdParty/Airwindows/Chorus/ChorusProc.cpp"
}
AudioEffect* aw_make_Chorus (void* cb) { return aw_Chorus::createEffectInstance ((audioMasterCallback) cb); }
