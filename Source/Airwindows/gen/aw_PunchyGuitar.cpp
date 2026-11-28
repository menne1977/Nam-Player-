#include "../audioeffectx.h"
namespace aw_PunchyGuitar
{
#include "../../../ThirdParty/Airwindows/PunchyGuitar/PunchyGuitar.h"
#include "../../../ThirdParty/Airwindows/PunchyGuitar/PunchyGuitar.cpp"
#include "../../../ThirdParty/Airwindows/PunchyGuitar/PunchyGuitarProc.cpp"
}
AudioEffect* aw_make_PunchyGuitar (void* cb) { return aw_PunchyGuitar::createEffectInstance ((audioMasterCallback) cb); }
