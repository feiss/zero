using PngZero = Zero.Png.Zero;

internal static class Program
{
    private static void Main()
    {
        const int w = 256, h = 256;
        byte[] fb = new byte[w * h * 3];
        for (int y = 0; y < h; y++)
        {
            for (int x = 0; x < w; x++)
            {
                int i = (y * w + x) * 3;
                fb[i + 0] = (byte)y;
                fb[i + 1] = (byte)x;
                fb[i + 2] = (byte)(255 - x);
            }
        }
        PngZero.Open("rgb.png", w, h, 3, 1);
        PngZero.Update(fb);
        PngZero.Close();
    }
}
