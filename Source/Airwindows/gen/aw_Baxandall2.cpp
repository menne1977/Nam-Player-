#include "../audioeffectx.h"
namespace aw_Baxandall2
{
#include "../../../ThirdParty/Airwindows/Baxandall2/Baxandall2.h"
#include "../../../ThirdParty/Airwindows/Baxandall2/Baxandall2.cpp"
#include "../../../ThirdParty/Airwindows/Baxandall2/Baxandall2Proc.cpp"
}
AudioEffect* aw_make_Baxandall2 (void* cb) { return aw_Baxandall2::createEffectInstance ((audioMasterCallback) cb); }
