#include "../plugin_sdk/plugin_sdk.hpp"

PLUGIN_NAME( "God Complex" );
SUPPORTED_CHAMPIONS(champion_id::Draven);

#include "god_draven.h"

PLUGIN_API bool on_sdk_load( plugin_sdk_core* plugin_sdk_good )
{
    DECLARE_GLOBALS( plugin_sdk_good );

    switch (myhero->get_champion())
    {
    case champion_id::Draven:
        god_draven::load();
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
    default:
        break;
    }
}
