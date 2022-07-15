#include "../plugin_sdk/plugin_sdk.hpp"

PLUGIN_NAME( "god complex" );
SUPPORTED_CHAMPIONS(champion_id::Draven, champion_id::Tristana, champion_id::Nilah, champion_id::Kindred);

#include "god_draven.h"
#include "god_trist.h"
#include "god_nilah.h"
#include "god_kindred.h"

PLUGIN_API bool on_sdk_load( plugin_sdk_core* plugin_sdk_good )
{
    DECLARE_GLOBALS( plugin_sdk_good );

    switch (myhero->get_champion())
    {
    case champion_id::Draven:
        god_draven::load();
        break;
    case champion_id::Tristana:
        god_trist::load();
        break;
    case champion_id::Nilah:
        god_nilah::load();
        break;
    case champion_id::Kindred:
        god_kindred::load();
        break;
    default:
        return false;
    }

    return true;
}

PLUGIN_API void on_sdk_unload()
{
    switch (myhero->get_champion())
    {
    case champion_id::Draven:
        god_draven::unload();
        break;
    case champion_id::Tristana:
        god_trist::unload();
        break;
    case champion_id::Nilah:
        god_nilah::unload();
        break;
    case champion_id::Kindred:
        god_kindred::unload();
        break;
    default:
        break;
    }
}
