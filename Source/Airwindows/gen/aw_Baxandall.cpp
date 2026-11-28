#include "../audioeffectx.h"
namespace aw_Baxandall
{
#include "../../../ThirdParty/Airwindows/Baxandall/Baxandall.h"
#include "../../../ThirdParty/Airwindows/Baxandall/Baxandall.cpp"
#include "../../../ThirdParty/Airwindows/Baxandall/BaxandallProc.cpp"
}
AudioEffect* aw_make_Baxandall (void* cb) { return aw_Baxandall::createEffectInstance ((audioMasterCallback) cb); }
