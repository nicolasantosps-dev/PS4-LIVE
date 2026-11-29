#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/select.h>

#include <Common.h>
#include "plugin_common.h"

#define PORT 9025

static pthread_t serverThread;
static int running = 0;
static uint64_t frames = 0;
static uint32_t bufferIndex = 0;
static uint32_t videoHandle = 0;
static uint32_t buffersSeen = 0;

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
    __atomic_add_fetch(&frames, 1,
        __ATOMIC_RELAXED);

    __atomic_store_n(&bufferIndex,
        displayBufferIndex, __ATOMIC_RELAXED);

    __atomic_store_n(&videoHandle,
        videoOutHandle, __ATOMIC_RELAXED);

    if (displayBufferIndex < 32)
    {
        __atomic_fetch_or(&buffersSeen,
            1u << displayBufferIndex,
            __ATOMIC_RELAXED);
    }

    return HOOK_CONTINUE(
        sceGnmSubmitAndFlipCommandBuffers,
        int32_t(*)(uint32_t, void **, uint32_t *,
        void **, uint32_t *, uint32_t,
        uint32_t, uint32_t, int64_t),
        count,
        dcbGpuAddrs,
        dcbSizesInBytes,
        ccbGpuAddrs,
        ccbSizesInBytes,
        videoOutHandle,
        displayBufferIndex,
        flipMode,
        flipArg
    );
}

static void *serverMain(void *arg)
{
    int server = socket(AF_INET, SOCK_STREAM, 0);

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

        char body[2048];
        char response[2560];

        uint64_t total = __atomic_load_n(
            &frames, __ATOMIC_RELAXED);

        uint32_t index = __atomic_load_n(
            &bufferIndex, __ATOMIC_RELAXED);

        uint32_t handle = __atomic_load_n(
            &videoHandle, __ATOMIC_RELAXED);

        uint32_t seen = __atomic_load_n(
            &buffersSeen, __ATOMIC_RELAXED);

        snprintf(body, sizeof(body),
            "<html><head>"
            "<meta name='viewport' "
            "content='width=device-width,initial-scale=1'>"
            "<meta http-equiv='refresh' content='1'>"
            "</head>"
            "<body style='background:#101018;"
            "color:white;font-family:Arial;padding:24px'>"
            "<h1 style='color:#a78bfa'>PS4 LIVE</h1>"
            "<p>PRX V0.4 - BUFFER TEST</p>"
            "<h2 style='color:#22c55e'>JOGO CONECTADO</h2>"
            "<p>Frames detectados:</p>"
            "<h1>%llu</h1>"
            "<hr>"
            "<p>Buffer atual: %u</p>"
            "<p>Buffers detectados: %u</p>"
            "<p>Video Handle: %u</p>"
            "<p>Captura de imagem: PENDENTE</p>"
            "</body></html>",
            (unsigned long long)total,
            index,
            (unsigned int)__builtin_popcount(seen),
            handle);

        snprintf(response, sizeof(response),
            "HTTP/1.1 200 OK\r\n"
            "Content-Type: text/html\r\n"
            "Cache-Control: no-store\r\n"
            "Connection: close\r\n"
            "Content-Length: %zu\r\n\r\n%s",
            strlen(body), body);

        send(client, response, strlen(response), 0);
        close(client);
    }

    close(server);
    return NULL;
}

attr_public const char *g_pluginName = "ps4_live";
attr_public const char *g_pluginDesc = "Buffer Detection";
attr_public const char *g_pluginAuth = "PS4 LIVE";
attr_public uint32_t g_pluginVersion = 0x00000400;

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

    HOOK32(sceGnmSubmitAndFlipCommandBuffers);

    NotifyStatic(TEX_ICON_SYSTEM,
        "PS4 LIVE V04: Buffer Test!");

    return 0;
}

int32_t attr_public plugin_unload(
    int32_t argc, const char *argv[])
{
    __atomic_store_n(&running, 0,
        __ATOMIC_RELAXED);

    pthread_join(serverThread, NULL);

    UNHOOK(sceGnmSubmitAndFlipCommandBuffers);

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
