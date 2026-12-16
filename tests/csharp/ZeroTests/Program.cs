using System;
using System.Drawing;
using System.IO;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Windows.Forms;
using FormZero = Zero.WinForms.Zero;
using PngZero = Zero.Png.Zero;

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

    private static IntPtr LParam(int x, int y)
    {
        return (IntPtr)((y << 16) | (x & 0xFFFF));
    }

    private static void CheckColor(Color actual, int r, int g, int b, string msg)
    {
        Check(actual.R == r && actual.G == g && actual.B == b,
            msg + " got " + actual.R + "," + actual.G + "," + actual.B);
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
        const uint WM_MOUSEMOVE = 0x0200;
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
