#include "../audioeffectx.h"
namespace aw_PointyGuitar
{
#include "../../../ThirdParty/Airwindows/PointyGuitar/PointyGuitar.h"
#include "../../../ThirdParty/Airwindows/PointyGuitar/PointyGuitar.cpp"
#include "../../../ThirdParty/Airwindows/PointyGuitar/PointyGuitarProc.cpp"
}
AudioEffect* aw_make_PointyGuitar (void* cb) { return aw_PointyGuitar::createEffectInstance ((audioMasterCallback) cb); }
