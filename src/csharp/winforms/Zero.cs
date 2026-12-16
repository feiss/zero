using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Runtime.InteropServices;
using System.Windows.Forms;

namespace Zero.WinForms
{
    /// <summary>ZERO WinForms backend with nearest-neighbor scaling and input events.</summary>
    public static class Zero
    {
        public const int Resize = 1;
        public const int KeyDown = 2;
        public const int KeyUp = 3;
        public const int MouseDown = 4;
        public const int MouseUp = 5;
        public const int MouseMove = 6;
        public const int MouseEnter = 7;
        public const int MouseLeave = 8;

        public const int Shift = 1;
        public const int Control = 2;
        public const int Alt = 4;
        public const int Super = 8;

        public const int MouseLeft = 0;
        public const int MouseRight = 1;
        public const int MouseMiddle = 2;

        private static Form form;
        private static Panel surface;
        private static Bitmap frame;
        private static byte[] converted;
        private static byte[] palette;
        private static int width = 1;
        private static int height = 1;
        private static int depth = 3;
        private static int scale = 1;
        private static bool closed;
        private static Action<int, int, int> handler;

        internal static Form Window { get { return form; } }
        internal static Panel Surface { get { return surface; } }
        internal static Bitmap Frame { get { return frame; } }

        private static int Modifiers()
        {
            int mods = 0;
            Keys keys = System.Windows.Forms.Control.ModifierKeys;
            if ((keys & Keys.Shift) != 0) mods |= Shift;
            if ((keys & Keys.Control) != 0) mods |= Control;
            if ((keys & Keys.Alt) != 0) mods |= Alt;
            return mods;
        }

        private static int MouseButtonIndex(MouseEventArgs e)
        {
            if (e.Button == MouseButtons.Left) return MouseLeft;
            if (e.Button == MouseButtons.Right) return MouseRight;
            if (e.Button == MouseButtons.Middle) return MouseMiddle;
            return -1;
        }

        private static void Emit(int type, int p1, int p2)
        {
            Action<int, int, int> h = handler;
            if (h != null) h(type, p1, p2);
        }

        private static void OnPaint(object sender, PaintEventArgs e)
        {
            if (frame == null) return;
            Graphics g = e.Graphics;
            g.InterpolationMode = InterpolationMode.NearestNeighbor;
            g.PixelOffsetMode = PixelOffsetMode.Half;
            g.DrawImage(frame, new Rectangle(0, 0, surface.ClientSize.Width, surface.ClientSize.Height),
                0, 0, width, height, GraphicsUnit.Pixel);
        }

        public static void Open(string title, int w, int h, int d, int s)
        {
            if (form != null) Close();

            width = w > 0 ? w : 1;
            height = h > 0 ? h : 1;
            depth = d == 1 ? 1 : (d == 3 ? 3 : 4);
            scale = s > 0 ? s : 1;
            palette = null;
            closed = false;

            form = new Form();
            form.AutoScaleMode = AutoScaleMode.None;
            form.Text = title ?? "";
            form.ClientSize = new Size(width * scale, height * scale);
            form.FormBorderStyle = FormBorderStyle.FixedSingle;
            form.MaximizeBox = false;
            form.StartPosition = FormStartPosition.CenterScreen;
            form.KeyPreview = true;

            surface = new Panel();
            surface.Location = new Point(0, 0);
            surface.Size = new Size(width * scale, height * scale);
            surface.BackColor = Color.Black;
            surface.TabStop = true;
            form.Controls.Add(surface);

            frame = new Bitmap(width, height, PixelFormat.Format32bppArgb);
            converted = new byte[width * height * 4];

            form.KeyDown += (snd, e) => Emit(KeyDown, e.KeyValue, Modifiers());
            form.KeyUp += (snd, e) => Emit(KeyUp, e.KeyValue, Modifiers());
            form.Resize += (snd, e) => Emit(Resize, form.ClientSize.Width, form.ClientSize.Height);
            form.FormClosed += (snd, e) => { closed = true; };

            surface.Paint += OnPaint;
            surface.MouseDown += (snd, e) => {
                int b = MouseButtonIndex(e);
                if (b >= 0) Emit(MouseDown, b, Modifiers());
            };
            surface.MouseUp += (snd, e) => {
                int b = MouseButtonIndex(e);
                if (b >= 0) Emit(MouseUp, b, Modifiers());
            };
            surface.MouseMove += (snd, e) => Emit(MouseMove, e.X / scale, e.Y / scale);
            surface.MouseEnter += (snd, e) => Emit(MouseEnter, 0, 0);
            surface.MouseLeave += (snd, e) => Emit(MouseLeave, 0, 0);

            form.Show();
            Application.DoEvents();
        }

        public static bool Update(byte[] framebuffer, byte[] pal = null)
        {
            if (form == null || frame == null || closed) return false;
            if (pal != null) palette = (byte[])pal.Clone();

            int pixels = width * height;
            if (depth == 1)
            {
                if (palette == null) return false;
                for (int i = 0; i < pixels; i++)
                {
                    int idx = framebuffer[i];
                    converted[i * 4 + 0] = palette[idx * 3 + 2];
                    converted[i * 4 + 1] = palette[idx * 3 + 1];
                    converted[i * 4 + 2] = palette[idx * 3 + 0];
                    converted[i * 4 + 3] = 255;
                }
            }
            else if (depth == 3)
            {
                for (int i = 0; i < pixels; i++)
                {
                    converted[i * 4 + 0] = framebuffer[i * 3 + 2];
                    converted[i * 4 + 1] = framebuffer[i * 3 + 1];
                    converted[i * 4 + 2] = framebuffer[i * 3 + 0];
                    converted[i * 4 + 3] = 255;
                }
            }
            else
            {
                for (int i = 0; i < pixels; i++)
                {
                    converted[i * 4 + 0] = framebuffer[i * 4 + 2];
                    converted[i * 4 + 1] = framebuffer[i * 4 + 1];
                    converted[i * 4 + 2] = framebuffer[i * 4 + 0];
                    converted[i * 4 + 3] = framebuffer[i * 4 + 3];
                }
            }

            BitmapData data = frame.LockBits(new Rectangle(0, 0, width, height),
                ImageLockMode.WriteOnly, PixelFormat.Format32bppArgb);
            try
            {
                Marshal.Copy(converted, 0, data.Scan0, converted.Length);
            }
            finally
            {
                frame.UnlockBits(data);
            }

            surface.Invalidate();
            surface.Update();
            Application.DoEvents();
            return !closed;
        }

        public static void Events(Action<int, int, int> callback)
        {
            handler = callback;
        }

        public static void Close()
        {
            if (form != null)
            {
                try { form.Close(); form.Dispose(); }
                catch { }
                form = null;
            }
            if (surface != null)
            {
                try { surface.Dispose(); }
                catch { }
                surface = null;
            }
            if (frame != null)
            {
                frame.Dispose();
                frame = null;
            }
            converted = null;
            palette = null;
            handler = null;
            closed = false;
        }
    }
}
