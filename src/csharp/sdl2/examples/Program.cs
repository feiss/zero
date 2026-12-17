using System;
using SdlZero = Zero.Sdl2.Zero;

internal static class Program
{
    private static bool running = true;

    private static void OnEvent(int type, int p1, int p2)
    {
        if (type == SdlZero.KeyDown || type == SdlZero.MouseUp)
            running = false;
    }

    private static void Main()
    {
        const int w = 320, h = 200;
        byte[] fb = new byte[w * h * 4];
        for (int y = 0; y < h; y++)
        {
            for (int x = 0; x < w; x++)
            {
                int i = (y * w + x) * 4;
                fb[i + 0] = (byte)(x * 255 / (w - 1));
                fb[i + 1] = (byte)(y * 255 / (h - 1));
                fb[i + 2] = 64;
                fb[i + 3] = 255;
            }
        }
        SdlZero.Open("Zero SDL2 demo", w, h, 4, 2);
        SdlZero.Events(OnEvent);
        while (running)
        {
            if (!SdlZero.Update(fb)) break;
        }
        SdlZero.Close();
    }
}
