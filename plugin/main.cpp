#include <stdint.h>
#include "plugin_common.h"

extern "C" {

attr_public const char *g_pluginName = "ps4_live";
attr_public const char *g_pluginDesc = "PS4 LIVE Test";
attr_public const char *g_pluginAuth = "PS4 LIVE";
attr_public uint32_t g_pluginVersion = 0x00000100;

int32_t attr_public plugin_load(
    int32_t argc, const char *argv[])
{
    NotifyStatic(
        TEX_ICON_SYSTEM,
        "PS4 LIVE: Plugin carregado!"
    );

    return 0;
}

int32_t attr_public plugin_unload(
    int32_t argc, const char *argv[])
{
    return 0;
}

s32 attr_module_hidden module_start(
    s64 argc, const void *args)
{
    return 0;
}

s32 attr_module_hidden module_stop(
    s64 argc, const void *args)
{
    return 0;
}

}
