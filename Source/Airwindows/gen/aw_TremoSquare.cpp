#include "../audioeffectx.h"
namespace aw_TremoSquare
{
#include "../../../ThirdParty/Airwindows/TremoSquare/TremoSquare.h"
#include "../../../ThirdParty/Airwindows/TremoSquare/TremoSquare.cpp"
#include "../../../ThirdParty/Airwindows/TremoSquare/TremoSquareProc.cpp"
}
AudioEffect* aw_make_TremoSquare (void* cb) { return aw_TremoSquare::createEffectInstance ((audioMasterCallback) cb); }
