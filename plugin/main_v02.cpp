#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>

#include "plugin_common.h"

#define PORT 9025

static pthread_t serverThread;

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

    const char response[] =
        "HTTP/1.1 200 OK\r\n"
        "Content-Type: text/plain\r\n"
        "Connection: close\r\n"
        "Content-Length: 26\r\n"
        "\r\n"
        "PS4 LIVE - JOGO CONECTADO!";

    while (1)
    {
        int client = accept(server, NULL, NULL);

        if (client >= 0)
        {
            send(client, response,
                strlen(response), 0);

            close(client);
        }
    }

    close(server);
    return NULL;
}

attr_public const char *g_pluginName = "ps4_live";
attr_public const char *g_pluginDesc = "PS4 LIVE Network Test";
attr_public const char *g_pluginAuth = "PS4 LIVE";
attr_public uint32_t g_pluginVersion = 0x00000200;

int32_t attr_public plugin_load(
    int32_t argc, const char *argv[])
{
    if (pthread_create(&serverThread, NULL,
        serverMain, NULL) != 0)
        return -1;

    NotifyStatic(
        TEX_ICON_SYSTEM,
        "PS4 LIVE V02: Iniciando servidor!"
    );

    return 0;
}

int32_t attr_public plugin_unload(
    int32_t argc, const char *argv[])
{
    pthread_cancel(serverThread);
    pthread_join(serverThread, NULL);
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
