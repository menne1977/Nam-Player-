#include "../audioeffectx.h"
namespace aw_FromTape
{
#include "../../../ThirdParty/Airwindows/FromTape/FromTape.h"
#include "../../../ThirdParty/Airwindows/FromTape/FromTape.cpp"
#include "../../../ThirdParty/Airwindows/FromTape/FromTapeProc.cpp"
}
AudioEffect* aw_make_FromTape (void* cb) { return aw_FromTape::createEffectInstance ((audioMasterCallback) cb); }
