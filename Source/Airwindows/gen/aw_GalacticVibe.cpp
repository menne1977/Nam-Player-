#include "../audioeffectx.h"
namespace aw_GalacticVibe
{
#include "../../../ThirdParty/Airwindows/GalacticVibe/GalacticVibe.h"
#include "../../../ThirdParty/Airwindows/GalacticVibe/GalacticVibe.cpp"
#include "../../../ThirdParty/Airwindows/GalacticVibe/GalacticVibeProc.cpp"
}
AudioEffect* aw_make_GalacticVibe (void* cb) { return aw_GalacticVibe::createEffectInstance ((audioMasterCallback) cb); }
