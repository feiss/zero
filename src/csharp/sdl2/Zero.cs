using System;
using System.Runtime.InteropServices;

namespace Zero.Sdl2
{
    /// <summary>ZERO SDL2 backend using direct P/Invoke, no external .NET packages.</summary>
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

        private const uint SDL_INIT_VIDEO = 0x20;
        private const int SDL_WINDOWPOS_CENTERED = 0x2FFF0000;
        private const uint SDL_WINDOW_SHOWN = 0x4;
        private const uint SDL_RENDERER_ACCELERATED = 0x2;
        private const int SDL_TEXTUREACCESS_STREAMING = 1;
        private const uint SDL_PIXELFORMAT_RGBA32 = 0x16762004;
        private const int SDL_BLENDMODE_NONE = 0;

        private const uint SDL_QUIT = 0x100;
        private const uint SDL_WINDOWEVENT = 0x200;
        private const uint SDL_KEYDOWN = 0x300;
        private const uint SDL_KEYUP = 0x301;
        private const uint SDL_MOUSEMOTION = 0x400;
        private const uint SDL_MOUSEBUTTONDOWN = 0x401;
        private const uint SDL_MOUSEBUTTONUP = 0x402;

        private const byte SDL_WINDOWEVENT_RESIZED = 5;
        private const byte SDL_WINDOWEVENT_SIZE_CHANGED = 6;
        private const byte SDL_WINDOWEVENT_ENTER = 10;
        private const byte SDL_WINDOWEVENT_LEAVE = 11;

        private const byte SDL_BUTTON_LEFT = 1;
        private const byte SDL_BUTTON_MIDDLE = 2;
        private const byte SDL_BUTTON_RIGHT = 3;

        private const int KMOD_SHIFT = 0x0003;
        private const int KMOD_CTRL = 0x00C0;
        private const int KMOD_ALT = 0x0300;
        private const int KMOD_GUI = 0x0C00;

        [StructLayout(LayoutKind.Sequential)]
        private struct SdlRect
        {
            public int X, Y, W, H;
        }

        [StructLayout(LayoutKind.Explicit, Size = 56)]
        private struct SdlEvent
        {
            [FieldOffset(0)] public uint Type;
            [FieldOffset(20)] public int KeySym;
            [FieldOffset(24)] public ushort KeyMod;
            [FieldOffset(16)] public byte ButtonButton;
            [FieldOffset(20)] public int MotionX;
            [FieldOffset(24)] public int MotionY;
            [FieldOffset(12)] public byte WindowEvent;
            [FieldOffset(16)] public int WindowData1;
            [FieldOffset(20)] public int WindowData2;
        }

        [DllImport("SDL2", CallingConvention = CallingConvention.Cdecl)]
        private static extern int SDL_Init(uint flags);
        [DllImport("SDL2", CallingConvention = CallingConvention.Cdecl)]
        private static extern void SDL_Quit();
        [DllImport("SDL2", CallingConvention = CallingConvention.Cdecl)]
        private static extern IntPtr SDL_CreateWindow(
            [MarshalAs(UnmanagedType.LPUTF8Str)] string title,
            int x, int y, int w, int h, uint flags);
        [DllImport("SDL2", CallingConvention = CallingConvention.Cdecl)]
        private static extern void SDL_DestroyWindow(IntPtr window);
        [DllImport("SDL2", CallingConvention = CallingConvention.Cdecl)]
        private static extern IntPtr SDL_CreateRenderer(IntPtr window, int index, uint flags);
        [DllImport("SDL2", CallingConvention = CallingConvention.Cdecl)]
        private static extern void SDL_DestroyRenderer(IntPtr renderer);
        [DllImport("SDL2", CallingConvention = CallingConvention.Cdecl)]
        private static extern IntPtr SDL_CreateTexture(
            IntPtr renderer, uint format, int access, int w, int h);
        [DllImport("SDL2", CallingConvention = CallingConvention.Cdecl)]
        private static extern void SDL_DestroyTexture(IntPtr texture);
        [DllImport("SDL2", CallingConvention = CallingConvention.Cdecl)]
        private static extern int SDL_SetTextureBlendMode(IntPtr texture, int blendMode);
        [DllImport("SDL2", CallingConvention = CallingConvention.Cdecl)]
        private static extern int SDL_UpdateTexture(
            IntPtr texture, IntPtr rect, IntPtr pixels, int pitch);
        [DllImport("SDL2", CallingConvention = CallingConvention.Cdecl)]
        private static extern int SDL_RenderClear(IntPtr renderer);
        [DllImport("SDL2", CallingConvention = CallingConvention.Cdecl)]
        private static extern int SDL_RenderCopy(
            IntPtr renderer, IntPtr texture, IntPtr srcrect, ref SdlRect dstrect);
        [DllImport("SDL2", CallingConvention = CallingConvention.Cdecl)]
        private static extern void SDL_RenderPresent(IntPtr renderer);
        [DllImport("SDL2", CallingConvention = CallingConvention.Cdecl)]
        private static extern int SDL_PollEvent(out SdlEvent evt);
        [DllImport("SDL2", CallingConvention = CallingConvention.Cdecl)]
        private static extern int SDL_GetModState();

        private static IntPtr window = IntPtr.Zero;
        private static IntPtr renderer = IntPtr.Zero;
        private static IntPtr texture = IntPtr.Zero;
        private static int width = 1;
        private static int height = 1;
        private static int depth = 3;
        private static int scale = 1;
        private static byte[] converted;
        private static byte[] palette;
        private static Action<int, int, int> handler;

        private static int Modifiers(int mod)
        {
            int outMods = 0;
            if ((mod & KMOD_SHIFT) != 0) outMods |= Shift;
            if ((mod & KMOD_CTRL) != 0) outMods |= Control;
            if ((mod & KMOD_ALT) != 0) outMods |= Alt;
            if ((mod & KMOD_GUI) != 0) outMods |= Super;
            return outMods;
        }

        private static int ButtonCode(byte button)
        {
            if (button == SDL_BUTTON_LEFT) return MouseLeft;
            if (button == SDL_BUTTON_RIGHT) return MouseRight;
            if (button == SDL_BUTTON_MIDDLE) return MouseMiddle;
            return -1;
        }

        private static void Emit(int type, int p1, int p2)
        {
            Action<int, int, int> h = handler;
            if (h != null) h(type, p1, p2);
        }

        public static void Open(string title, int w, int h, int d, int s = 1)
        {
            if (window != IntPtr.Zero) Close();

            width = w > 0 ? w : 1;
            height = h > 0 ? h : 1;
            depth = d == 1 ? 1 : (d == 3 ? 3 : 4);
            scale = s > 0 ? s : 1;
            palette = null;

            if (SDL_Init(SDL_INIT_VIDEO) != 0) return;
            window = SDL_CreateWindow(title ?? "Zero", SDL_WINDOWPOS_CENTERED,
                SDL_WINDOWPOS_CENTERED, width * scale, height * scale, SDL_WINDOW_SHOWN);
            if (window == IntPtr.Zero) return;
            renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
            if (renderer == IntPtr.Zero) renderer = SDL_CreateRenderer(window, -1, 0);
            if (renderer == IntPtr.Zero) return;
            texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32,
                SDL_TEXTUREACCESS_STREAMING, width, height);
            if (texture == IntPtr.Zero) return;
            SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_NONE);
            converted = new byte[width * height * 4];
        }

        public static bool Update(byte[] framebuffer, byte[] pal = null)
        {
            if (window == IntPtr.Zero || renderer == IntPtr.Zero ||
                texture == IntPtr.Zero || converted == null)
            {
                return false;
            }
            if (pal != null) palette = (byte[])pal.Clone();
            if (depth == 1 && palette == null) return false;

            int pixels = width * height;
            if (depth == 1)
            {
                for (int i = 0; i < pixels; i++)
                {
                    int idx = framebuffer[i];
                    converted[i * 4 + 0] = palette[idx * 3 + 0];
                    converted[i * 4 + 1] = palette[idx * 3 + 1];
                    converted[i * 4 + 2] = palette[idx * 3 + 2];
                    converted[i * 4 + 3] = 255;
                }
            }
            else if (depth == 3)
            {
                for (int i = 0; i < pixels; i++)
                {
                    converted[i * 4 + 0] = framebuffer[i * 3 + 0];
                    converted[i * 4 + 1] = framebuffer[i * 3 + 1];
                    converted[i * 4 + 2] = framebuffer[i * 3 + 2];
                    converted[i * 4 + 3] = 255;
                }
            }
            else
            {
                Buffer.BlockCopy(framebuffer, 0, converted, 0, pixels * 4);
            }

            GCHandle pin = GCHandle.Alloc(converted, GCHandleType.Pinned);
            try
            {
                SDL_UpdateTexture(texture, IntPtr.Zero, pin.AddrOfPinnedObject(), width * 4);
            }
            finally
            {
                pin.Free();
            }

            SDL_RenderClear(renderer);
            SdlRect dst = new SdlRect { X = 0, Y = 0, W = width * scale, H = height * scale };
            SDL_RenderCopy(renderer, texture, IntPtr.Zero, ref dst);
            SDL_RenderPresent(renderer);

            bool alive = true;
            SdlEvent evt;
            while (SDL_PollEvent(out evt) != 0)
            {
                if (evt.Type == SDL_QUIT)
                {
                    alive = false;
                }
                else if (evt.Type == SDL_KEYDOWN || evt.Type == SDL_KEYUP)
                {
                    Emit(evt.Type == SDL_KEYDOWN ? KeyDown : KeyUp,
                        evt.KeySym, Modifiers(evt.KeyMod));
                }
                else if (evt.Type == SDL_MOUSEBUTTONDOWN || evt.Type == SDL_MOUSEBUTTONUP)
                {
                    int button = ButtonCode(evt.ButtonButton);
                    if (button >= 0)
                    {
                        Emit(evt.Type == SDL_MOUSEBUTTONDOWN ? MouseDown : MouseUp,
                            button, Modifiers(SDL_GetModState()));
                    }
                }
                else if (evt.Type == SDL_MOUSEMOTION)
                {
                    Emit(MouseMove, evt.MotionX / scale, evt.MotionY / scale);
                }
                else if (evt.Type == SDL_WINDOWEVENT)
                {
                    if (evt.WindowEvent == SDL_WINDOWEVENT_ENTER)
                    {
                        Emit(MouseEnter, 0, 0);
                    }
                    else if (evt.WindowEvent == SDL_WINDOWEVENT_LEAVE)
                    {
                        Emit(MouseLeave, 0, 0);
                    }
                    else if (evt.WindowEvent == SDL_WINDOWEVENT_RESIZED ||
                             evt.WindowEvent == SDL_WINDOWEVENT_SIZE_CHANGED)
                    {
                        Emit(Resize, evt.WindowData1, evt.WindowData2);
                    }
                }
            }
            return alive;
        }

        public static void Events(Action<int, int, int> callback)
        {
            handler = callback;
        }

        public static void Close()
        {
            if (texture != IntPtr.Zero)
            {
                SDL_DestroyTexture(texture);
                texture = IntPtr.Zero;
            }
            if (renderer != IntPtr.Zero)
            {
                SDL_DestroyRenderer(renderer);
                renderer = IntPtr.Zero;
            }
            if (window != IntPtr.Zero)
            {
                SDL_DestroyWindow(window);
                window = IntPtr.Zero;
            }
            SDL_Quit();
            converted = null;
            palette = null;
            handler = null;
        }
    }
}
