#include <stdio.h>
#include <stdarg.h>
#include <stdint.h>
#include <string.h>

#define sceVideoOutRegisterBuffers_hook register_v05_hook
#define plugin_load plugin_load_v05
#define plugin_unload plugin_unload_v05
#define g_pluginVersion g_pluginVersion_v05
#define g_pluginDesc g_pluginDesc_v05
#define snprintf snprintf_v06

static uint32_t imageWidth = 0;
static uint32_t imageHeight = 0;
static uint32_t imagePitch = 0;
static uint32_t imageFormat = 0;
static uint32_t imageTiling = 0;

static int snprintf_v06(
    char *dst, size_t size,
    const char *format, ...)
{
    va_list args;
    va_start(args, format);

    int result = vsnprintf(
        dst, size, format, args);

    va_end(args);

    if (result >= 0 &&
        (size_t)result < size &&
        strstr(dst, "REGISTER TEST"))
    {
        char *end = strstr(dst, "</body>");

        if (end)
        {
            size_t used = end - dst;

            int extra = snprintf_v06(
                end, size - used,
                "<hr>"
                "<h2>BUFFER INFO</h2>"
                "<p>Resolucao: %u x %u</p>"
                "<p>Pitch: %u</p>"
                "<p>Formato: 0x%08x</p>"
                "<p>Tiling: %u</p>"
                "</body></html>",
                __atomic_load_n(&imageWidth,
                    __ATOMIC_RELAXED),
                __atomic_load_n(&imageHeight,
                    __ATOMIC_RELAXED),
                __atomic_load_n(&imagePitch,
                    __ATOMIC_RELAXED),
                __atomic_load_n(&imageFormat,
                    __ATOMIC_RELAXED),
                __atomic_load_n(&imageTiling,
                    __ATOMIC_RELAXED));

            if (extra >= 0)
                result = used + extra;
        }

        char *version = strstr(dst, "V0.5");

        if (version)
            version[3] = '6';
    }

    return result;
}

#include "main_v05.cpp"

#undef sceVideoOutRegisterBuffers_hook
#undef plugin_load
#undef plugin_unload
#undef g_pluginVersion
#undef g_pluginDesc
#undef snprintf

int32_t sceVideoOutRegisterBuffers_hook(
    int32_t handle,
    int32_t startIndex,
    void * const *addresses,
    int32_t count,
    const OrbisVideoOutBufferAttribute *attribute)
{
    int32_t result = register_v05_hook(
        handle, startIndex, addresses,
        count, attribute);

    if (result >= 0 && attribute)
    {
        __atomic_store_n(&imageWidth,
            attribute->width,
            __ATOMIC_RELAXED);

        __atomic_store_n(&imageHeight,
            attribute->height,
            __ATOMIC_RELAXED);

        __atomic_store_n(&imagePitch,
            attribute->pixelPitch,
            __ATOMIC_RELAXED);

        __atomic_store_n(&imageFormat,
            (uint32_t)attribute->format,
            __ATOMIC_RELAXED);

        __atomic_store_n(&imageTiling,
            (uint32_t)attribute->tmode,
            __ATOMIC_RELAXED);
    }

    return result;
}

attr_public const char *g_pluginDesc =
    "Buffer Attribute Test";

attr_public uint32_t g_pluginVersion =
    0x00000600;

int32_t attr_public plugin_load(
    int32_t argc, const char *argv[])
{
    __atomic_store_n(&running, 1,
        __ATOMIC_RELAXED);

    if (pthread_create(&serverThread, NULL,
        serverMain, NULL) != 0)
    {
        __atomic_store_n(&running, 0,
            __ATOMIC_RELAXED);

        return -1;
    }

    HOOK32(sceVideoOutRegisterBuffers);
    HOOK32(sceGnmSubmitAndFlipCommandBuffers);

    NotifyStatic(TEX_ICON_SYSTEM,
        "PS4 LIVE V06: Buffer Info!");

    return 0;
}

int32_t attr_public plugin_unload(
    int32_t argc, const char *argv[])
{
    return plugin_unload_v05(argc, argv);
}
