#include "../audioeffectx.h"
namespace aw_Fracture2
{
#include "../../../ThirdParty/Airwindows/Fracture2/Fracture2.h"
#include "../../../ThirdParty/Airwindows/Fracture2/Fracture2.cpp"
#include "../../../ThirdParty/Airwindows/Fracture2/Fracture2Proc.cpp"
}
AudioEffect* aw_make_Fracture2 (void* cb) { return aw_Fracture2::createEffectInstance ((audioMasterCallback) cb); }
