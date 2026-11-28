#include "../audioeffectx.h"
namespace aw_kPlateC
{
#include "../../../ThirdParty/Airwindows/kPlateC/kPlateC.h"
#include "../../../ThirdParty/Airwindows/kPlateC/kPlateC.cpp"
#include "../../../ThirdParty/Airwindows/kPlateC/kPlateCProc.cpp"
}
AudioEffect* aw_make_kPlateC (void* cb) { return aw_kPlateC::createEffectInstance ((audioMasterCallback) cb); }
