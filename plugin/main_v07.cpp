#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/mman.h>

#include <Common.h>
#include <orbis/VideoOut.h>
#include "plugin_common.h"

#define PORT 9025

static pthread_t serverThread;
static int running = 0;

static uint64_t frames = 0;
static uint32_t bufferIndex = 0;
static uint32_t registrations = 0;

static uint32_t imageWidth = 0;
static uint32_t imageHeight = 0;
static uint32_t imagePitch = 0;
static uint32_t imageFormat = 0;
static uint32_t imageTiling = 0;

static uintptr_t bufferAddresses[32];

int32_t sceGnmSubmitAndFlipCommandBuffers(
    uint32_t count,
    void *dcbGpuAddrs[],
    uint32_t *dcbSizesInBytes,
    void *ccbGpuAddrs[],
    uint32_t *ccbSizesInBytes,
    uint32_t videoOutHandle,
    uint32_t displayBufferIndex,
    uint32_t flipMode,
    int64_t flipArg
);

HOOK_INIT(sceGnmSubmitAndFlipCommandBuffers);
HOOK_INIT(sceVideoOutRegisterBuffers);

int32_t sceVideoOutRegisterBuffers_hook(
    int32_t handle,
    int32_t startIndex,
    void * const *addresses,
    int32_t count,
    const OrbisVideoOutBufferAttribute *attribute)
{
    int32_t result = HOOK_CONTINUE(
        sceVideoOutRegisterBuffers,
        int32_t(*)(int32_t, int32_t,
        void * const *, int32_t,
        const OrbisVideoOutBufferAttribute *),
        handle, startIndex, addresses,
        count, attribute
    );

    if (result >= 0 && addresses &&
        startIndex >= 0 && startIndex < 32 &&
        count > 0 && count <= 32)
    {
        for (int i = 0;
            i < count && startIndex + i < 32;
            i++)
        {
            __atomic_store_n(
                &bufferAddresses[startIndex + i],
                (uintptr_t)addresses[i],
                __ATOMIC_RELAXED);
        }

        if (attribute)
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

        __atomic_add_fetch(&registrations,
            1, __ATOMIC_RELAXED);
    }

    return result;
}

int32_t sceGnmSubmitAndFlipCommandBuffers_hook(
    uint32_t count,
    void *dcbGpuAddrs[],
    uint32_t *dcbSizesInBytes,
    void *ccbGpuAddrs[],
    uint32_t *ccbSizesInBytes,
    uint32_t videoOutHandle,
    uint32_t displayBufferIndex,
    uint32_t flipMode,
    int64_t flipArg)
{
    __atomic_add_fetch(&frames,
        1, __ATOMIC_RELAXED);

    __atomic_store_n(&bufferIndex,
        displayBufferIndex,
        __ATOMIC_RELAXED);

    return HOOK_CONTINUE(
        sceGnmSubmitAndFlipCommandBuffers,
        int32_t(*)(uint32_t, void **,
        uint32_t *, void **, uint32_t *,
        uint32_t, uint32_t, uint32_t,
        int64_t),
        count, dcbGpuAddrs,
        dcbSizesInBytes, ccbGpuAddrs,
        ccbSizesInBytes, videoOutHandle,
        displayBufferIndex, flipMode,
        flipArg
    );
}

static int checkMemory(uintptr_t address)
{
    if (!address)
        return -2;

    long pageSize = sysconf(_SC_PAGESIZE);

    if (pageSize <= 0)
        return -3;

    uintptr_t aligned = address -
        (address % (uintptr_t)pageSize);

    char status = 0;

    return mincore(
        (void *)aligned,
        (size_t)pageSize,
        &status);
}

static void *serverMain(void *arg)
{
    int server = socket(AF_INET,
        SOCK_STREAM, 0);

    if (server < 0)
        return NULL;

    int opt = 1;

    setsockopt(server, SOL_SOCKET,
        SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));

    addr.sin_family = AF_INET;
    addr.sin_port = htons(PORT);
    addr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(server,
        (struct sockaddr *)&addr,
        sizeof(addr)) < 0)
    {
        close(server);
        return NULL;
    }

    if (listen(server, 4) < 0)
    {
        close(server);
        return NULL;
    }

    while (__atomic_load_n(&running,
        __ATOMIC_RELAXED))
    {
        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(server, &fds);

        struct timeval timeout = {0, 200000};

        if (select(server + 1, &fds,
            NULL, NULL, &timeout) <= 0)
            continue;

        int client = accept(server, NULL, NULL);

        if (client < 0)
            continue;

        struct timeval sendTimeout = {1, 0};

        setsockopt(client, SOL_SOCKET,
            SO_SNDTIMEO, &sendTimeout,
            sizeof(sendTimeout));

        uint64_t total = __atomic_load_n(
            &frames, __ATOMIC_RELAXED);

        uint32_t index = __atomic_load_n(
            &bufferIndex, __ATOMIC_RELAXED);

        uintptr_t address = 0;

        if (index < 32)
        {
            address = __atomic_load_n(
                &bufferAddresses[index],
                __ATOMIC_RELAXED);
        }

        int memoryResult = checkMemory(address);

        const char *memoryStatus =
            memoryResult == 0 ?
            "PAGINA MAPEADA" :
            "NAO CONFIRMADA";

        char body[4096];
        char response[4608];

        snprintf(body, sizeof(body),
            "<html><head>"
            "<meta name='viewport' "
            "content='width=device-width,"
            "initial-scale=1'>"
            "<meta http-equiv='refresh' "
            "content='2'>"
            "</head>"
            "<body style='background:#101018;"
            "color:white;font-family:Arial;"
            "padding:24px'>"
            "<h1 style='color:#a78bfa'>"
            "PS4 LIVE</h1>"
            "<p>PRX V0.7 - MEMORY TEST</p>"
            "<h2 style='color:#22c55e'>"
            "JOGO CONECTADO</h2>"
            "<p>Frames detectados:</p>"
            "<h1>%llu</h1>"
            "<hr>"
            "<p>Buffer atual: %u</p>"
            "<p>Endereco: 0x%llx</p>"
            "<p>Registros: %u</p>"
            "<p>Resolucao: %u x %u</p>"
            "<p>Pitch: %u</p>"
            "<p>Formato: 0x%08x</p>"
            "<p>Tiling: %u</p>"
            "<hr>"
            "<h2>MEMORY TEST</h2>"
            "<p>Resultado: %d</p>"
            "<h3>%s</h3>"
            "<p>Leitura de pixels: PENDENTE</p>"
            "</body></html>",
            (unsigned long long)total,
            index,
            (unsigned long long)address,
            __atomic_load_n(&registrations,
                __ATOMIC_RELAXED),
            __atomic_load_n(&imageWidth,
                __ATOMIC_RELAXED),
            __atomic_load_n(&imageHeight,
                __ATOMIC_RELAXED),
            __atomic_load_n(&imagePitch,
                __ATOMIC_RELAXED),
            __atomic_load_n(&imageFormat,
                __ATOMIC_RELAXED),
            __atomic_load_n(&imageTiling,
                __ATOMIC_RELAXED),
            memoryResult,
            memoryStatus);

        snprintf(response, sizeof(response),
            "HTTP/1.1 200 OK\r\n"
            "Content-Type: text/html\r\n"
            "Cache-Control: no-store\r\n"
            "Connection: close\r\n"
            "Content-Length: %zu\r\n\r\n%s",
            strlen(body), body);

        send(client, response,
            strlen(response), 0);

        close(client);
    }

    close(server);
    return NULL;
}

attr_public const char *g_pluginName =
    "ps4_live";

attr_public const char *g_pluginDesc =
    "Memory Mapping Test";

attr_public const char *g_pluginAuth =
    "PS4 LIVE";

attr_public uint32_t g_pluginVersion =
    0x00000700;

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
        "PS4 LIVE V07: Memory Test!");

    return 0;
}

int32_t attr_public plugin_unload(
    int32_t argc, const char *argv[])
{
    __atomic_store_n(&running, 0,
        __ATOMIC_RELAXED);

    pthread_join(serverThread, NULL);

    UNHOOK(sceGnmSubmitAndFlipCommandBuffers);
    UNHOOK(sceVideoOutRegisterBuffers);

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
