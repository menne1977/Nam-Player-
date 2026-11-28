#include "../audioeffectx.h"
namespace aw_VerbTiny
{
#include "../../../ThirdParty/Airwindows/VerbTiny/VerbTiny.h"
#include "../../../ThirdParty/Airwindows/VerbTiny/VerbTiny.cpp"
#include "../../../ThirdParty/Airwindows/VerbTiny/VerbTinyProc.cpp"
}
AudioEffect* aw_make_VerbTiny (void* cb) { return aw_VerbTiny::createEffectInstance ((audioMasterCallback) cb); }
