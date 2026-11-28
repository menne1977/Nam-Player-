#include "../audioeffectx.h"
namespace aw_Facet
{
#include "../../../ThirdParty/Airwindows/Facet/Facet.h"
#include "../../../ThirdParty/Airwindows/Facet/Facet.cpp"
#include "../../../ThirdParty/Airwindows/Facet/FacetProc.cpp"
}
AudioEffect* aw_make_Facet (void* cb) { return aw_Facet::createEffectInstance ((audioMasterCallback) cb); }
