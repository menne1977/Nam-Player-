#include "../audioeffectx.h"
namespace aw_Tape
{
#include "../../../ThirdParty/Airwindows/Tape/Tape.h"
#include "../../../ThirdParty/Airwindows/Tape/Tape.cpp"
#include "../../../ThirdParty/Airwindows/Tape/TapeProc.cpp"
}
AudioEffect* aw_make_Tape (void* cb) { return aw_Tape::createEffectInstance ((audioMasterCallback) cb); }
