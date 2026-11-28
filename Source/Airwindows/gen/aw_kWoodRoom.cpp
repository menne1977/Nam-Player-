#include "../audioeffectx.h"
namespace aw_kWoodRoom
{
#include "../../../ThirdParty/Airwindows/kWoodRoom/kWoodRoom.h"
#include "../../../ThirdParty/Airwindows/kWoodRoom/kWoodRoom.cpp"
#include "../../../ThirdParty/Airwindows/kWoodRoom/kWoodRoomProc.cpp"
}
AudioEffect* aw_make_kWoodRoom (void* cb) { return aw_kWoodRoom::createEffectInstance ((audioMasterCallback) cb); }
