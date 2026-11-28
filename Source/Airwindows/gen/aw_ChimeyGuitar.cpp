#include "../audioeffectx.h"
namespace aw_ChimeyGuitar
{
#include "../../../ThirdParty/Airwindows/ChimeyGuitar/ChimeyGuitar.h"
#include "../../../ThirdParty/Airwindows/ChimeyGuitar/ChimeyGuitar.cpp"
#include "../../../ThirdParty/Airwindows/ChimeyGuitar/ChimeyGuitarProc.cpp"
}
AudioEffect* aw_make_ChimeyGuitar (void* cb) { return aw_ChimeyGuitar::createEffectInstance ((audioMasterCallback) cb); }
