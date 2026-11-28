#include "../audioeffectx.h"
namespace aw_VariMu
{
#include "../../../ThirdParty/Airwindows/VariMu/VariMu.h"
#include "../../../ThirdParty/Airwindows/VariMu/VariMu.cpp"
#include "../../../ThirdParty/Airwindows/VariMu/VariMuProc.cpp"
}
AudioEffect* aw_make_VariMu (void* cb) { return aw_VariMu::createEffectInstance ((audioMasterCallback) cb); }
