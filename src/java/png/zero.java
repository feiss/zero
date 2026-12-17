// ZERO Java PNG backend - writes PNG files using only the JDK.

import java.io.ByteArrayOutputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.util.zip.CRC32;

public final class zero {
    private static int width = 1;
    private static int height = 1;
    private static int depth = 3;
    private static int scale = 1;
    private static String filename = "";
    private static byte[] palette = null;

    private zero() {}

    public static void zero_open(String target, int w, int h, int d, int s) {
        width = w > 0 ? w : 1;
        height = h > 0 ? h : 1;
        depth = d == 1 ? 1 : (d == 4 ? 4 : 3);
        scale = s > 0 ? s : 1;
        filename = target != null ? target : "";
        palette = null;
    }

    private static void putU32(ByteArrayOutputStream out, int value) {
        out.write((value >>> 24) & 0xFF);
        out.write((value >>> 16) & 0xFF);
        out.write((value >>> 8) & 0xFF);
        out.write(value & 0xFF);
    }

    private static int adler32(byte[] data) {
        int a = 1;
        int b = 0;
        for (byte value : data) {
            a = (a + (value & 0xFF)) % 65521;
            b = (b + a) % 65521;
        }
        return (b << 16) | a;
    }

    private static byte[] zlibStore(byte[] raw) {
        ByteArrayOutputStream out = new ByteArrayOutputStream();
        out.write(0x78);
        out.write(0x01);
        int offset = 0;
        do {
            int remaining = raw.length - offset;
            int len = Math.min(65535, remaining);
            boolean last = offset + len == raw.length;
            out.write(last ? 1 : 0);
            out.write(len & 0xFF);
            out.write((len >>> 8) & 0xFF);
            int inv = (~len) & 0xFFFF;
            out.write(inv & 0xFF);
            out.write((inv >>> 8) & 0xFF);
            out.write(raw, offset, len);
            offset += len;
        } while (offset < raw.length);
        putU32(out, adler32(raw));
        return out.toByteArray();
    }

    private static void writeChunk(ByteArrayOutputStream out, String tag, byte[] data) {
        putU32(out, data.length);
        byte[] tagBytes = new byte[4];
        for (int i = 0; i < 4; i++) {
            tagBytes[i] = (byte) tag.charAt(i);
        }
        out.write(tagBytes, 0, 4);
        if (data.length > 0) out.write(data, 0, data.length);
        CRC32 crc = new CRC32();
        crc.update(tagBytes, 0, 4);
        if (data.length > 0) crc.update(data, 0, data.length);
        putU32(out, (int) crc.getValue());
    }

    private static boolean writePng(String name, int w, int h, int channels, byte[] pixels) {
        int stride = w * channels;
        byte[] raw = new byte[h * (stride + 1)];
        for (int y = 0; y < h; y++) {
            int row = y * (stride + 1);
            raw[row] = 0;
            System.arraycopy(pixels, y * stride, raw, row + 1, stride);
        }
        byte[] idat = zlibStore(raw);

        byte[] ihdr = new byte[13];
        ihdr[0] = (byte) (w >>> 24);
        ihdr[1] = (byte) (w >>> 16);
        ihdr[2] = (byte) (w >>> 8);
        ihdr[3] = (byte) w;
        ihdr[4] = (byte) (h >>> 24);
        ihdr[5] = (byte) (h >>> 16);
        ihdr[6] = (byte) (h >>> 8);
        ihdr[7] = (byte) h;
        ihdr[8] = 8;
        ihdr[9] = (byte) (channels == 3 ? 2 : 6);
        ihdr[10] = 0;
        ihdr[11] = 0;
        ihdr[12] = 0;

        ByteArrayOutputStream png = new ByteArrayOutputStream();
        byte[] signature = {(byte) 0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
        png.write(signature, 0, signature.length);
        writeChunk(png, "IHDR", ihdr);
        writeChunk(png, "IDAT", idat);
        writeChunk(png, "IEND", new byte[0]);

        try (FileOutputStream file = new FileOutputStream(name)) {
            file.write(png.toByteArray());
            return true;
        } catch (IOException err) {
            return false;
        }
    }

    public static boolean zero_update(byte[] fb, byte[] pal) {
        if (pal != null) {
            palette = new byte[256 * 3];
            System.arraycopy(pal, 0, palette, 0, 256 * 3);
        }
        if (depth == 1 && palette == null) return false;

        int outW = width * scale;
        int outH = height * scale;
        int channels = depth == 3 ? 3 : 4;
        byte[] pixels = new byte[outW * outH * channels];

        for (int y = 0; y < outH; y++) {
            int sy = y / scale;
            for (int x = 0; x < outW; x++) {
                int sx = x / scale;
                int dst = (y * outW + x) * channels;
                if (depth == 1) {
                    int idx = fb[sy * width + sx] & 0xFF;
                    pixels[dst + 0] = palette[idx * 3 + 0];
                    pixels[dst + 1] = palette[idx * 3 + 1];
                    pixels[dst + 2] = palette[idx * 3 + 2];
                    pixels[dst + 3] = (byte) 255;
                } else if (depth == 3) {
                    int src = (sy * width + sx) * 3;
                    pixels[dst + 0] = fb[src + 0];
                    pixels[dst + 1] = fb[src + 1];
                    pixels[dst + 2] = fb[src + 2];
                } else {
                    int src = (sy * width + sx) * 4;
                    pixels[dst + 0] = fb[src + 0];
                    pixels[dst + 1] = fb[src + 1];
                    pixels[dst + 2] = fb[src + 2];
                    pixels[dst + 3] = fb[src + 3];
                }
            }
        }
        return writePng(filename, outW, outH, channels, pixels);
    }

    public static void zero_close() {
        palette = null;
    }
}
