#include "../audioeffectx.h"
namespace aw_Baxandall3
{
#include "../../../ThirdParty/Airwindows/Baxandall3/Baxandall3.h"
#include "../../../ThirdParty/Airwindows/Baxandall3/Baxandall3.cpp"
#include "../../../ThirdParty/Airwindows/Baxandall3/Baxandall3Proc.cpp"
}
AudioEffect* aw_make_Baxandall3 (void* cb) { return aw_Baxandall3::createEffectInstance ((audioMasterCallback) cb); }
