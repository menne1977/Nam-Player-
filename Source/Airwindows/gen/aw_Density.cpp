#include "../audioeffectx.h"
namespace aw_Density
{
#include "../../../ThirdParty/Airwindows/Density/Density.h"
#include "../../../ThirdParty/Airwindows/Density/Density.cpp"
#include "../../../ThirdParty/Airwindows/Density/DensityProc.cpp"
}
AudioEffect* aw_make_Density (void* cb) { return aw_Density::createEffectInstance ((audioMasterCallback) cb); }
