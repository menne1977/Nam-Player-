#include "../audioeffectx.h"
namespace aw_Compresaturator
{
#include "../../../ThirdParty/Airwindows/Compresaturator/Compresaturator.h"
#include "../../../ThirdParty/Airwindows/Compresaturator/Compresaturator.cpp"
#include "../../../ThirdParty/Airwindows/Compresaturator/CompresaturatorProc.cpp"
}
AudioEffect* aw_make_Compresaturator (void* cb) { return aw_Compresaturator::createEffectInstance ((audioMasterCallback) cb); }
