#include <stdio.h>
#include "../../_common/graphics.h"
#include "../../_common/log.h"

#define FRAME_WIDTH 1920
#define FRAME_HEIGHT 1080
#define FRAME_DEPTH 4

std::stringstream debugLogStream;

int frameID = 0;

void drawInterface(Scene2D *scene)
{
    for (int y = 0; y < FRAME_HEIGHT; y++)
    {
        for (int x = 0; x < FRAME_WIDTH; x++)
        {
            Color color = {12, 8, 22};

            if (y < 120)
                color = Color{90, 35, 180};

            if (x > 360 && x < 1560 &&
                y > 250 && y < 850)
                color = Color{30, 18, 50};

            if (x > 710 && x < 1210 &&
                y > 650 && y < 750)
                color = Color{130, 50, 230};

            scene->DrawPixel(x, y, color);
        }
    }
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
