#include "../audioeffectx.h"
namespace aw_HardVacuum
{
#include "../../../ThirdParty/Airwindows/HardVacuum/HardVacuum.h"
#include "../../../ThirdParty/Airwindows/HardVacuum/HardVacuum.cpp"
#include "../../../ThirdParty/Airwindows/HardVacuum/HardVacuumProc.cpp"
}
AudioEffect* aw_make_HardVacuum (void* cb) { return aw_HardVacuum::createEffectInstance ((audioMasterCallback) cb); }
