#include "../audioeffectx.h"
namespace aw_Fracture
{
#include "../../../ThirdParty/Airwindows/Fracture/Fracture.h"
#include "../../../ThirdParty/Airwindows/Fracture/Fracture.cpp"
#include "../../../ThirdParty/Airwindows/Fracture/FractureProc.cpp"
}
AudioEffect* aw_make_Fracture (void* cb) { return aw_Fracture::createEffectInstance ((audioMasterCallback) cb); }
