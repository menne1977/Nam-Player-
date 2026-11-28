#include "../audioeffectx.h"
namespace aw_ChimeyGuitar2
{
#include "../../../ThirdParty/Airwindows/ChimeyGuitar2/ChimeyGuitar2.h"
#include "../../../ThirdParty/Airwindows/ChimeyGuitar2/ChimeyGuitar2.cpp"
#include "../../../ThirdParty/Airwindows/ChimeyGuitar2/ChimeyGuitar2Proc.cpp"
}
AudioEffect* aw_make_ChimeyGuitar2 (void* cb) { return aw_ChimeyGuitar2::createEffectInstance ((audioMasterCallback) cb); }
