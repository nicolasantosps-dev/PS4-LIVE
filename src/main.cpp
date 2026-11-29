#include <stdio.h>
#include <string.h>
#include "../../_common/graphics.h"
#include "../../_common/log.h"

#define FRAME_WIDTH 1920
#define FRAME_HEIGHT 1080
#define FRAME_DEPTH 4

std::stringstream debugLogStream;
int frameID = 0;

const char* alphabet =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";

const unsigned char font[][7] = {
    {14,17,17,31,17,17,17},
    {30,17,17,30,17,17,30},
    {14,17,16,16,16,17,14},
    {30,17,17,17,17,17,30},
    {31,16,16,30,16,16,31},
    {31,16,16,30,16,16,16},
    {14,17,16,23,17,17,15},
    {17,17,17,31,17,17,17},
    {31,4,4,4,4,4,31},
    {7,2,2,2,18,18,12},
    {17,18,20,24,20,18,17},
    {16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17},
    {17,25,21,19,17,17,17},
    {14,17,17,17,17,17,14},
    {30,17,17,30,16,16,16},
    {14,17,17,17,21,18,13},
    {30,17,17,30,20,18,17},
    {15,16,16,14,1,1,30},
    {31,4,4,4,4,4,4},
    {17,17,17,17,17,17,14},
    {17,17,17,17,17,10,4},
    {17,17,17,21,21,21,10},
    {17,17,10,4,10,17,17},
    {17,17,10,4,4,4,4},
    {31,1,2,4,8,16,31},
    {14,17,19,21,25,17,14},
    {4,12,4,4,4,4,14},
    {14,17,1,2,4,8,31},
    {30,1,1,14,1,1,30},
    {2,6,10,18,31,2,2},
    {31,16,16,30,1,1,30},
    {14,16,16,30,17,17,14},
    {31,1,2,4,8,8,8},
    {14,17,17,14,17,17,14},
    {14,17,17,15,1,1,14}
};

void rect(Scene2D* scene, int x, int y,
          int w, int h, Color color)
{
    for (int j = y; j < y + h; j++)
    {
        for (int i = x; i < x + w; i++)
        {
            if (i >= 0 && i < FRAME_WIDTH &&
                j >= 0 && j < FRAME_HEIGHT)
                scene->DrawPixel(i, j, color);
        }
    }
}

void drawText(Scene2D* scene, const char* text,
              int x, int y, int scale, Color color)
{
    while (*text)
    {
        const char* p = strchr(alphabet, *text);

        if (p)
        {
            int index = p - alphabet;

            for (int r = 0; r < 7; r++)
            {
                for (int c = 0; c < 5; c++)
                {
                    if (font[index][r] & (1 << (4-c)))
                    {
                        rect(scene,
                             x + c * scale,
                             y + r * scale,
                             scale, scale, color);
                    }
                }
            }
        }

        x += 6 * scale;
        text++;
    }
}

void centerText(Scene2D* scene, const char* text,
                int y, int scale, Color color)
{
    int width = strlen(text) * 6 * scale - scale;

    drawText(scene, text,
             (FRAME_WIDTH - width) / 2,
             y, scale, color);
}

void drawInterface(Scene2D* scene)
{
    Color bg = {8, 6, 14};
    Color purple = {65, 20, 125};
    Color panel = {22, 12, 35};
    Color button = {95, 30, 170};
    Color white = {255, 255, 255};
    Color gray = {160, 150, 180};

    rect(scene, 0, 0, 1920, 1080, bg);
    rect(scene, 0, 0, 1920, 130, purple);

    drawText(scene, "PS4 LIVE",
             65, 40, 7, white);

    drawText(scene, "V03 ALPHA",
             1510, 48, 5, white);

    rect(scene, 300, 240, 1320, 660, panel);

    centerText(scene, "PS4 LIVE",
               340, 14, white);

    centerText(scene, "TRANSMISSAO DE GAMEPLAY",
               490, 6, gray);

    rect(scene, 510, 610, 900, 120, button);

    centerText(scene, "INICIAR TRANSMISSAO",
               649, 6, white);

    centerText(scene, "CAPTURA EM DESENVOLVIMENTO",
               800, 5, gray);

    drawText(scene, "OFFLINE",
             65, 1000, 5, gray);
}

int main()
{
    setvbuf(stdout, NULL, _IONBF, 0);

    auto scene = new Scene2D(
        FRAME_WIDTH,
        FRAME_HEIGHT,
        FRAME_DEPTH
    );

    if (!scene->Init(0xC000000, 2))
    {
        for (;;);
    }

    scene->FrameBufferClear();

    for (;;)
    {
        drawInterface(scene);

        scene->SubmitFlip(frameID);
        scene->FrameWait(frameID);
        scene->FrameBufferSwap();

        frameID++;
    }

    return 0;
}
