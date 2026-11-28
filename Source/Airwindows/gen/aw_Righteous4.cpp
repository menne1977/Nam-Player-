#include "../audioeffectx.h"
namespace aw_Righteous4
{
#include "../../../ThirdParty/Airwindows/Righteous4/Righteous4.h"
#include "../../../ThirdParty/Airwindows/Righteous4/Righteous4.cpp"
#include "../../../ThirdParty/Airwindows/Righteous4/Righteous4Proc.cpp"
}
AudioEffect* aw_make_Righteous4 (void* cb) { return aw_Righteous4::createEffectInstance ((audioMasterCallback) cb); }
