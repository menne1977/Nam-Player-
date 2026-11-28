#include "../audioeffectx.h"
namespace aw_Srsly3
{
#include "../../../ThirdParty/Airwindows/Srsly3/Srsly3.h"
#include "../../../ThirdParty/Airwindows/Srsly3/Srsly3.cpp"
#include "../../../ThirdParty/Airwindows/Srsly3/Srsly3Proc.cpp"
}
AudioEffect* aw_make_Srsly3 (void* cb) { return aw_Srsly3::createEffectInstance ((audioMasterCallback) cb); }
