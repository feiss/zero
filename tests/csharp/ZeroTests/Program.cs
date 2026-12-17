using System;
using System.Drawing;
using System.IO;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Windows.Forms;
using FormZero = Zero.WinForms.Zero;
using PngZero = Zero.Png.Zero;
using SdlZero = Zero.Sdl2.Zero;

internal static class Program
{
    private static int checks = 0;

    private static void Check(bool condition, string message)
    {
        checks++;
        if (!condition) throw new Exception("FAIL: " + message);
    }

    [DllImport("user32.dll")]
    private static extern IntPtr SendMessage(IntPtr hWnd, uint msg, IntPtr wParam, IntPtr lParam);

    [DllImport("user32.dll")]
    private static extern bool PostMessage(IntPtr hWnd, uint msg, IntPtr wParam, IntPtr lParam);

    [DllImport("SDL2", CallingConvention = CallingConvention.Cdecl)]
    private static extern void mock_reset();
    [DllImport("SDL2", CallingConvention = CallingConvention.Cdecl)]
    private static extern void mock_push_key(uint type, int sym, int mod);
    [DllImport("SDL2", CallingConvention = CallingConvention.Cdecl)]
    private static extern void mock_push_button(uint type, int button);
    [DllImport("SDL2", CallingConvention = CallingConvention.Cdecl)]
    private static extern void mock_push_motion(int x, int y);
    [DllImport("SDL2", CallingConvention = CallingConvention.Cdecl)]
    private static extern void mock_push_window(int evt, int data1, int data2);
    [DllImport("SDL2", CallingConvention = CallingConvention.Cdecl)]
    private static extern void mock_push_quit();
    [DllImport("SDL2", CallingConvention = CallingConvention.Cdecl)]
    private static extern void mock_set_mod_state(int state);
    [DllImport("SDL2", CallingConvention = CallingConvention.Cdecl)]
    private static extern void mock_get_uploaded(byte[] output);
    [DllImport("SDL2", CallingConvention = CallingConvention.Cdecl)]
    private static extern int mock_get_update_pitch();
    [DllImport("SDL2", CallingConvention = CallingConvention.Cdecl)]
    private static extern void mock_get_dst_rect(int[] output);
    [DllImport("SDL2", CallingConvention = CallingConvention.Cdecl)]
    private static extern void mock_get_int_state(int[] output);

    private static IntPtr LParam(int x, int y)
    {
        return (IntPtr)((y << 16) | (x & 0xFFFF));
    }

    private static void CheckColor(Color actual, int r, int g, int b, string msg)
    {
        Check(actual.R == r && actual.G == g && actual.B == b,
            msg + " got " + actual.R + "," + actual.G + "," + actual.B);
    }

    private static int[] MockState()
    {
        int[] state = new int[20];
        mock_get_int_state(state);
        return state;
    }

    private static byte[] MockUploaded()
    {
        byte[] data = new byte[4096];
        mock_get_uploaded(data);
        return data;
    }

    private static void CheckSdl2()
    {
        const uint SDL_KEYDOWN = 0x300;
        const uint SDL_KEYUP = 0x301;
        const uint SDL_MOUSEBUTTONDOWN = 0x401;
        const uint SDL_MOUSEBUTTONUP = 0x402;
        const int KMOD_SHIFT = 0x0003;
        const int KMOD_CTRL = 0x00C0;
        const int KMOD_ALT = 0x0300;
        const int KMOD_GUI = 0x0C00;
        const byte WIN_ENTER = 10;
        const byte WIN_LEAVE = 11;
        const byte WIN_RESIZED = 5;

        mock_reset();
        SdlZero.Open("SDL C# test", 2, 2, 3, 2);
        int[] state = MockState();
        Check(state[0] == 1, "SDL_Init");
        Check(state[2] == 1 && state[4] == 4 && state[5] == 4, "SDL window scaled");
        Check(state[6] == 1, "SDL renderer");
        Check(state[8] == 1 && state[10] == 0x16762004 && state[11] == 1, "SDL texture format");
        Check(state[12] == 2 && state[13] == 2, "SDL texture size");

        byte[] fbRgb = {
            255, 0, 0, 0, 255, 0,
            0, 0, 255, 10, 20, 30
        };
        Check(SdlZero.Update(fbRgb), "SDL RGB update");
        Check(mock_get_update_pitch() == 8, "SDL update pitch");
        byte[] up = MockUploaded();
        Check(up[0] == 255 && up[1] == 0 && up[2] == 0 && up[3] == 255, "SDL red pixel");
        Check(up[4] == 0 && up[5] == 255 && up[6] == 0 && up[7] == 255, "SDL green pixel");
        Check(up[8] == 0 && up[9] == 0 && up[10] == 255 && up[11] == 255, "SDL blue pixel");
        Check(up[12] == 10 && up[13] == 20 && up[14] == 30 && up[15] == 255, "SDL last pixel");
        int[] dst = new int[4];
        mock_get_dst_rect(dst);
        Check(dst[0] == 0 && dst[1] == 0 && dst[2] == 4 && dst[3] == 4, "SDL dst rect");
        state = MockState();
        Check(state[15] == 1 && state[16] == 1 && state[17] == 1 && state[18] == 1,
            "SDL clear/copy/present");
        SdlZero.Close();
        state = MockState();
        Check(state[1] == 1 && state[3] == 1 && state[7] == 1 && state[9] == 1, "SDL cleanup");

        mock_reset();
        SdlZero.Open("SDL RGBA", 2, 2, 4, 1);
        byte[] fbRgba = {
            100, 0, 0, 255, 0, 100, 0, 128,
            0, 0, 100, 64, 10, 20, 30, 200
        };
        Check(SdlZero.Update(fbRgba), "SDL RGBA update");
        up = MockUploaded();
        Check(up[0] == 100 && up[3] == 255 && up[4] == 0 && up[5] == 100 && up[7] == 128,
            "SDL RGBA pixels");
        SdlZero.Close();

        mock_reset();
        SdlZero.Open("SDL indexed", 2, 2, 1, 1);
        byte[] pal = new byte[256 * 3];
        pal[0] = 255; pal[4] = 255; pal[8] = 255;
        pal[9] = 10; pal[10] = 20; pal[11] = 30;
        byte[] idx = { 0, 1, 2, 3 };
        byte[] idx2 = { 3, 2, 1, 0 };
        Check(!SdlZero.Update(idx), "SDL indexed guard");
        Check(MockState()[15] == 0, "SDL no upload on guard");
        Check(SdlZero.Update(idx, pal), "SDL indexed update");
        up = MockUploaded();
        Check(up[0] == 255 && up[1] == 0 && up[2] == 0 && up[3] == 255, "SDL indexed red");
        Check(up[12] == 10 && up[13] == 20 && up[14] == 30 && up[15] == 255, "SDL indexed last");
        Check(SdlZero.Update(idx2), "SDL palette reuse");
        up = MockUploaded();
        Check(up[0] == 10 && up[1] == 20 && up[2] == 30 && up[12] == 255, "SDL reused palette");
        SdlZero.Close();

        mock_reset();
        SdlZero.Open("SDL events", 2, 2, 4, 2);
        var events = new System.Collections.Generic.List<int[]>();
        SdlZero.Events((t, p1, p2) => events.Add(new[] { t, p1, p2 }));
        mock_push_key(SDL_KEYDOWN, 97, KMOD_SHIFT | KMOD_CTRL);
        mock_push_key(SDL_KEYUP, 98, KMOD_ALT | KMOD_GUI);
        mock_set_mod_state(KMOD_CTRL);
        mock_push_button(SDL_MOUSEBUTTONDOWN, 1);
        Check(SdlZero.Update(fbRgba), "SDL events update 1");
        Check(events.Count == 3, "SDL events count 1");
        Check(events[0][0] == SdlZero.KeyDown && events[0][1] == 97 &&
              events[0][2] == (SdlZero.Shift | SdlZero.Control), "SDL key down");
        Check(events[1][0] == SdlZero.KeyUp && events[1][1] == 98 &&
              events[1][2] == (SdlZero.Alt | SdlZero.Super), "SDL key up");
        Check(events[2][0] == SdlZero.MouseDown && events[2][1] == SdlZero.MouseLeft &&
              events[2][2] == SdlZero.Control, "SDL mouse down");

        events.Clear();
        mock_set_mod_state(0);
        mock_push_button(SDL_MOUSEBUTTONUP, 3);
        mock_push_button(SDL_MOUSEBUTTONDOWN, 2);
        mock_push_motion(10, 6);
        mock_push_window(WIN_ENTER, 0, 0);
        mock_push_window(WIN_LEAVE, 0, 0);
        mock_push_window(WIN_RESIZED, 320, 240);
        Check(SdlZero.Update(fbRgba), "SDL events update 2");
        Check(events.Count == 6, "SDL events count 2");
        Check(events[0][0] == SdlZero.MouseUp && events[0][1] == SdlZero.MouseRight, "SDL mouse up right");
        Check(events[1][0] == SdlZero.MouseDown && events[1][1] == SdlZero.MouseMiddle, "SDL middle down");
        Check(events[2][0] == SdlZero.MouseMove && events[2][1] == 5 && events[2][2] == 3,
            "SDL mouse move scaled");
        Check(events[3][0] == SdlZero.MouseEnter && events[4][0] == SdlZero.MouseLeave &&
              events[5][0] == SdlZero.Resize && events[5][1] == 320 && events[5][2] == 240,
            "SDL window events");

        mock_push_quit();
        Check(!SdlZero.Update(fbRgba), "SDL quit");
        SdlZero.Events(null);
        events.Clear();
        mock_push_key(SDL_KEYDOWN, 120, 0);
        Check(SdlZero.Update(fbRgba), "SDL update after handler cleared");
        Check(events.Count == 0, "SDL handler cleared");
        SdlZero.Close();
    }

    private static void CheckPngFiles()
    {
        string rgb = "cs_png_rgb.png";
        PngZero.Open(rgb, 2, 2, 3, 2);
        byte[] fbRgb = {
            255, 0, 0, 0, 255, 0,
            0, 0, 255, 10, 20, 30
        };
        Check(PngZero.Update(fbRgb), "PNG RGB update");
        Check(File.Exists(rgb) && new FileInfo(rgb).Length > 8, "PNG RGB file written");

        PngZero.Open("cs_png_rgba.png", 2, 2, 4, 1);
        byte[] fbRgba = {
            100, 0, 0, 255, 0, 100, 0, 128,
            0, 0, 100, 64, 10, 20, 30, 200
        };
        Check(PngZero.Update(fbRgba), "PNG RGBA update");

        byte[] pal = new byte[256 * 3];
        pal[0] = 255;                       // index 0: red
        pal[4] = 255;                       // index 1: green
        pal[8] = 255;                       // index 2: blue
        pal[9] = 10; pal[10] = 20; pal[11] = 30; // index 3
        PngZero.Open("cs_png_indexed.png", 2, 2, 1, 1);
        Check(!PngZero.Update(new byte[] { 0, 1, 2, 3 }), "PNG indexed guard");
        Check(PngZero.Update(new byte[] { 0, 1, 2, 3 }, pal), "PNG indexed update");
        Check(PngZero.Update(new byte[] { 3, 2, 1, 0 }), "PNG palette reuse");

        PngZero.Open("cs_png_guard.png", 2, 2, 1, 1);
        Check(!PngZero.Update(new byte[] { 0, 1, 2, 3 }), "PNG palette reset on open");
        Check(!File.Exists("cs_png_guard.png"), "PNG guard file not created");
        PngZero.Close();
    }

    private static void CheckWinForms()
    {
        byte[] fb3 = {
            255, 0, 0, 0, 255, 0,
            0, 0, 255, 255, 255, 255
        };
        FormZero.Open("CSharpZeroTest3", 2, 2, 3, 2);
        Check(FormZero.Window != null && FormZero.Surface != null, "Form created");
        Check(FormZero.Update(fb3), "WinForms RGB update");
        Panel surface = FormZero.Surface;
        using (Bitmap shot = new Bitmap(surface.Width, surface.Height))
        {
            surface.DrawToBitmap(shot, new Rectangle(0, 0, surface.Width, surface.Height));
            Check(shot.Width == 4 && shot.Height == 4, "surface scaled size");
            CheckColor(shot.GetPixel(0, 0), 255, 0, 0, "WinForms red top-left");
            CheckColor(shot.GetPixel(1, 1), 255, 0, 0, "WinForms scaled red");
            CheckColor(shot.GetPixel(2, 0), 0, 255, 0, "WinForms green top-right");
            CheckColor(shot.GetPixel(0, 2), 0, 0, 255, "WinForms blue bottom-left");
            CheckColor(shot.GetPixel(2, 2), 255, 255, 255, "WinForms white bottom-right");
        }
        FormZero.Close();
        Check(FormZero.Window == null, "WinForms closed");

        byte[] fb4 = {
            255, 0, 0, 255, 0, 255, 0, 128,
            0, 0, 255, 64, 255, 255, 0, 255
        };
        FormZero.Open("CSharpZeroTest4", 2, 2, 4, 1);
        Check(FormZero.Update(fb4), "WinForms RGBA update");
        CheckColor(FormZero.Frame.GetPixel(0, 0), 255, 0, 0, "WinForms frame red");
        CheckColor(FormZero.Frame.GetPixel(1, 0), 0, 255, 0, "WinForms frame green");
        CheckColor(FormZero.Frame.GetPixel(0, 1), 0, 0, 255, "WinForms frame blue");
        CheckColor(FormZero.Frame.GetPixel(1, 1), 255, 255, 0, "WinForms frame yellow");
        FormZero.Close();

        byte[] pal = new byte[256 * 3];
        pal[0] = 255;                       // index 0: red
        pal[4] = 255;                       // index 1: green
        pal[8] = 255;                       // index 2: blue
        pal[9] = 255; pal[10] = 255; pal[11] = 255; // index 3: white
        byte[] idx = { 0, 1, 2, 3 };
        byte[] idx2 = { 3, 2, 1, 0 };
        FormZero.Open("CSharpZeroTestI", 2, 2, 1, 1);
        Check(FormZero.Update(idx, pal), "WinForms indexed update");
        CheckColor(FormZero.Frame.GetPixel(0, 0), 255, 0, 0, "WinForms indexed red");
        CheckColor(FormZero.Frame.GetPixel(1, 0), 0, 255, 0, "WinForms indexed green");
        CheckColor(FormZero.Frame.GetPixel(0, 1), 0, 0, 255, "WinForms indexed blue");
        CheckColor(FormZero.Frame.GetPixel(1, 1), 255, 255, 255, "WinForms indexed white");
        Check(FormZero.Update(idx2), "WinForms palette reuse");
        CheckColor(FormZero.Frame.GetPixel(0, 0), 255, 255, 255, "WinForms reuse white");
        CheckColor(FormZero.Frame.GetPixel(1, 1), 255, 0, 0, "WinForms reuse red");
        FormZero.Close();

        FormZero.Open("CSharpZeroTestGuard", 2, 2, 1, 1);
        Check(!FormZero.Update(idx), "WinForms indexed guard");
        FormZero.Close();

        // Events
        FormZero.Open("CSharpZeroTestE", 2, 2, 4, 2);
        Form form = FormZero.Window;
        Panel panel = FormZero.Surface;
        _ = FormZero.Update(fb4); // drain startup events
        var events = new System.Collections.Generic.List<int[]>();
        FormZero.Events((t, p1, p2) => events.Add(new[] { t, p1, p2 }));
        events.Clear();

        const uint WM_KEYDOWN = 0x0100;
        const uint WM_KEYUP = 0x0101;
        const uint WM_LBUTTONDOWN = 0x0201;
        const uint WM_LBUTTONUP = 0x0202;
        SendMessage(form.Handle, WM_KEYDOWN, (IntPtr)'A', IntPtr.Zero);
        Check(events.Count == 1 && events[0][0] == FormZero.KeyDown && events[0][1] == 'A', "WinForms key down");
        events.Clear();
        SendMessage(form.Handle, WM_KEYUP, (IntPtr)'B', IntPtr.Zero);
        Check(events.Count == 1 && events[0][0] == FormZero.KeyUp && events[0][1] == 'B', "WinForms key up");

        events.Clear();
        SendMessage(panel.Handle, WM_LBUTTONDOWN, (IntPtr)(0x0004 | 0x0008), LParam(10, 6));
        Check(events.Count == 1 && events[0][0] == FormZero.MouseDown && events[0][1] == FormZero.MouseLeft, "WinForms mouse down");
        events.Clear();
        SendMessage(panel.Handle, WM_LBUTTONUP, IntPtr.Zero, LParam(10, 6));
        Check(events.Count == 1 && events[0][0] == FormZero.MouseUp && events[0][1] == FormZero.MouseLeft, "WinForms mouse up");
        events.Clear();
        MethodInfo move = typeof(Control).GetMethod("OnMouseMove", BindingFlags.Instance | BindingFlags.NonPublic);
        move.Invoke(panel, new object[] { new MouseEventArgs(MouseButtons.None, 0, 10, 6, 0) });
        Check(events.Count == 1 && events[0][0] == FormZero.MouseMove &&
              events[0][1] == 5 && events[0][2] == 3, "WinForms mouse move scaled");
        // MouseEnter / MouseLeave via protected event raisers.
        MethodInfo enter = typeof(Control).GetMethod("OnMouseEnter", BindingFlags.Instance | BindingFlags.NonPublic);
        MethodInfo leave = typeof(Control).GetMethod("OnMouseLeave", BindingFlags.Instance | BindingFlags.NonPublic);
        events.Clear();
        enter.Invoke(panel, new object[] { EventArgs.Empty });
        leave.Invoke(panel, new object[] { EventArgs.Empty });
        Check(events.Count == 2 && events[0][0] == FormZero.MouseEnter && events[1][0] == FormZero.MouseLeave,
            "WinForms mouse enter/leave");

        events.Clear();
        form.ClientSize = new Size(320, 240);
        Application.DoEvents();
        bool resizeSeen = false;
        foreach (int[] e in events)
            if (e[0] == FormZero.Resize && e[1] == 320 && e[2] == 240) resizeSeen = true;
        Check(resizeSeen, "WinForms resize event");

        events.Clear();
        PostMessage(form.Handle, WM_KEYDOWN, (IntPtr)'C', IntPtr.Zero);
        Check(FormZero.Update(fb4), "WinForms pump update");
        bool cSeen = false;
        foreach (int[] e in events)
            if (e[0] == FormZero.KeyDown && e[1] == 'C') cSeen = true;
        Check(cSeen, "WinForms posted key handled");

        FormZero.Events(null);
        events.Clear();
        SendMessage(form.Handle, WM_KEYDOWN, (IntPtr)'D', IntPtr.Zero);
        Check(events.Count == 0, "WinForms handler cleared");
        FormZero.Close();
    }

    [STAThread]
    private static int Main(string[] args)
    {
        try
        {
            CheckPngFiles();
            CheckSdl2();
            CheckWinForms();
            Console.WriteLine("csharp: " + checks + " checks, 0 failed");
            return 0;
        }
        catch (Exception ex)
        {
            Console.Error.WriteLine(ex.Message);
            Console.Error.WriteLine(ex.StackTrace);
            return 1;
        }
    }
}
