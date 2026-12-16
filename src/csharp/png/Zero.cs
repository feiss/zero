using System;
using System.Buffers.Binary;
using System.IO;
using System.IO.Compression;
using System.Text;

namespace Zero.Png
{
    /// <summary>ZERO PNG backend using only the .NET base class library.</summary>
    public static class Zero
    {
        private static int width = 1;
        private static int height = 1;
        private static int depth = 3;
        private static int scale = 1;
        private static string filename = "";
        private static byte[] palette = null;

        private static readonly uint[] CrcTable = BuildCrcTable();

        public static void Open(string target, int w, int h, int d, int s)
        {
            width = w > 0 ? w : 1;
            height = h > 0 ? h : 1;
            depth = d == 1 ? 1 : (d == 4 ? 4 : 3);
            scale = s > 0 ? s : 1;
            filename = target ?? "";
            palette = null;
        }

        public static bool Update(byte[] framebuffer, byte[] pal = null)
        {
            if (pal != null) palette = (byte[])pal.Clone();
            int outW = width * scale;
            int outH = height * scale;
            int channels = depth == 3 ? 3 : 4;
            if (depth == 1 && palette == null) return false;

            byte[] pixels = new byte[outW * outH * channels];
            for (int y = 0; y < outH; y++)
            {
                int sy = y / scale;
                for (int x = 0; x < outW; x++)
                {
                    int sx = x / scale;
                    int dst = (y * outW + x) * channels;
                    if (depth == 1)
                    {
                        int idx = framebuffer[sy * width + sx];
                        pixels[dst + 0] = palette[idx * 3 + 0];
                        pixels[dst + 1] = palette[idx * 3 + 1];
                        pixels[dst + 2] = palette[idx * 3 + 2];
                        pixels[dst + 3] = 255;
                    }
                    else if (depth == 3)
                    {
                        int src = (sy * width + sx) * 3;
                        pixels[dst + 0] = framebuffer[src + 0];
                        pixels[dst + 1] = framebuffer[src + 1];
                        pixels[dst + 2] = framebuffer[src + 2];
                    }
                    else
                    {
                        int src = (sy * width + sx) * 4;
                        pixels[dst + 0] = framebuffer[src + 0];
                        pixels[dst + 1] = framebuffer[src + 1];
                        pixels[dst + 2] = framebuffer[src + 2];
                        pixels[dst + 3] = framebuffer[src + 3];
                    }
                }
            }

            try
            {
                File.WriteAllBytes(filename, EncodePng(outW, outH, channels, pixels));
                return true;
            }
            catch (IOException)
            {
                return false;
            }
        }

        public static void Close()
        {
            palette = null;
        }

        private static byte[] EncodePng(int w, int h, int channels, byte[] pixels)
        {
            int stride = w * channels;
            byte[] raw = new byte[h * (stride + 1)];
            for (int y = 0; y < h; y++)
            {
                int row = y * (stride + 1);
                raw[row] = 0;
                Buffer.BlockCopy(pixels, y * stride, raw, row + 1, stride);
            }

            byte[] idat;
            using (var compressed = new MemoryStream())
            {
                using (var z = new ZLibStream(compressed, CompressionLevel.Optimal, true))
                {
                    z.Write(raw, 0, raw.Length);
                }
                idat = compressed.ToArray();
            }

            byte[] ihdr = new byte[13];
            BinaryPrimitives.WriteUInt32BigEndian(ihdr.AsSpan(0, 4), (uint)w);
            BinaryPrimitives.WriteUInt32BigEndian(ihdr.AsSpan(4, 4), (uint)h);
            ihdr[8] = 8;
            ihdr[9] = channels == 3 ? (byte)2 : (byte)6;
            ihdr[10] = 0;
            ihdr[11] = 0;
            ihdr[12] = 0;

            using (var png = new MemoryStream())
            {
                png.Write(new byte[] { 0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A }, 0, 8);
                WriteChunk(png, "IHDR", ihdr);
                WriteChunk(png, "IDAT", idat);
                WriteChunk(png, "IEND", Array.Empty<byte>());
                return png.ToArray();
            }
        }

        private static void WriteChunk(Stream stream, string type, byte[] data)
        {
            byte[] tag = Encoding.ASCII.GetBytes(type);
            Span<byte> len = stackalloc byte[4];
            BinaryPrimitives.WriteUInt32BigEndian(len, (uint)data.Length);
            stream.Write(len);
            stream.Write(tag, 0, 4);
            stream.Write(data, 0, data.Length);
            uint crc = 0xFFFFFFFFu;
            foreach (byte b in tag) crc = CrcTable[(crc ^ b) & 0xFF] ^ (crc >> 8);
            foreach (byte b in data) crc = CrcTable[(crc ^ b) & 0xFF] ^ (crc >> 8);
            crc ^= 0xFFFFFFFFu;
            Span<byte> crcBytes = stackalloc byte[4];
            BinaryPrimitives.WriteUInt32BigEndian(crcBytes, crc);
            stream.Write(crcBytes);
        }

        private static uint[] BuildCrcTable()
        {
            uint[] table = new uint[256];
            for (uint n = 0; n < 256; n++)
            {
                uint c = n;
                for (int k = 0; k < 8; k++)
                    c = (c & 1) != 0 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
                table[n] = c;
            }
            return table;
        }
    }
}
