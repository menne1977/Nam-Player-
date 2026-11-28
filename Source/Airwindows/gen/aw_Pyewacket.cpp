#include "../audioeffectx.h"
namespace aw_Pyewacket
{
#include "../../../ThirdParty/Airwindows/Pyewacket/Pyewacket.h"
#include "../../../ThirdParty/Airwindows/Pyewacket/Pyewacket.cpp"
#include "../../../ThirdParty/Airwindows/Pyewacket/PyewacketProc.cpp"
}
AudioEffect* aw_make_Pyewacket (void* cb) { return aw_Pyewacket::createEffectInstance ((audioMasterCallback) cb); }
