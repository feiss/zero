using System;
using FormZero = Zero.WinForms.Zero;

internal static class Program
{
    private static bool run = true;
    private static bool drawing = false;
    private static readonly byte[] fb = new byte[256 * 256 * 4];

    private static void OnEvent(int type, int p1, int p2)
    {
        if (type == FormZero.KeyDown) run = false;
        else if (type == FormZero.MouseDown) drawing = true;
        else if (type == FormZero.MouseUp) drawing = false;
        else if (type == FormZero.MouseMove && drawing && p1 >= 0 && p1 < 256 && p2 >= 0 && p2 < 256)
        {
            int i = (p2 * 256 + p1) * 4;
            fb[i] = fb[i + 1] = fb[i + 2] = fb[i + 3] = 255;
        }
    }

    [STAThread]
    private static void Main()
    {
        FormZero.Open("Zero C# WinForms - Paint example", 256, 256, 4, 1);
        FormZero.Events(OnEvent);
        while (run)
        {
            if (!FormZero.Update(fb)) break;
        }
        FormZero.Close();
    }
}
