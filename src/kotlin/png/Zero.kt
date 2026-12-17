// ZERO Kotlin PNG backend - writes PNG files using only the Kotlin/JVM standard library.

import java.io.ByteArrayOutputStream
import java.io.File
import java.util.zip.CRC32

object Zero {
    const val RESIZE = 1
    const val KEY_DOWN = 2
    const val KEY_UP = 3
    const val MOUSE_DOWN = 4
    const val MOUSE_UP = 5
    const val MOUSE_MOVE = 6
    const val MOUSE_ENTER = 7
    const val MOUSE_LEAVE = 8

    private var width = 1
    private var height = 1
    private var depth = 3
    private var scale = 1
    private var filename = ""
    private var palette: ByteArray? = null

    @JvmStatic
    fun zero_open(target: String, w: Int, h: Int, d: Int, s: Int) {
        width = if (w > 0) w else 1
        height = if (h > 0) h else 1
        depth = if (d == 1) 1 else if (d == 4) 4 else 3
        scale = if (s > 0) s else 1
        filename = target
        palette = null
    }

    private fun putU32(out: ByteArrayOutputStream, value: Int) {
        out.write((value ushr 24) and 0xFF)
        out.write((value ushr 16) and 0xFF)
        out.write((value ushr 8) and 0xFF)
        out.write(value and 0xFF)
    }

    private fun adler32(data: ByteArray): Int {
        var a = 1
        var b = 0
        for (value in data) {
            a = (a + (value.toInt() and 0xFF)) % 65521
            b = (b + a) % 65521
        }
        return (b shl 16) or a
    }

    private fun zlibStore(raw: ByteArray): ByteArray {
        val out = ByteArrayOutputStream()
        out.write(0x78)
        out.write(0x01)
        var offset = 0
        do {
            val remaining = raw.size - offset
            val len = minOf(65535, remaining)
            val last = offset + len == raw.size
            out.write(if (last) 1 else 0)
            out.write(len and 0xFF)
            out.write((len ushr 8) and 0xFF)
            val inv = len.inv() and 0xFFFF
            out.write(inv and 0xFF)
            out.write((inv ushr 8) and 0xFF)
            out.write(raw, offset, len)
            offset += len
        } while (offset < raw.size)
        putU32(out, adler32(raw))
        return out.toByteArray()
    }

    private fun writeChunk(out: ByteArrayOutputStream, tag: String, data: ByteArray) {
        putU32(out, data.size)
        val tagBytes = ByteArray(4)
        for (i in 0 until 4) tagBytes[i] = tag[i].code.toByte()
        out.write(tagBytes, 0, 4)
        if (data.isNotEmpty()) out.write(data, 0, data.size)
        val crc = CRC32()
        crc.update(tagBytes, 0, 4)
        if (data.isNotEmpty()) crc.update(data, 0, data.size)
        putU32(out, crc.value.toInt())
    }

    private fun writePng(name: String, w: Int, h: Int, channels: Int, pixels: ByteArray): Boolean {
        val stride = w * channels
        val raw = ByteArray(h * (stride + 1))
        for (y in 0 until h) {
            val row = y * (stride + 1)
            raw[row] = 0.toByte()
            System.arraycopy(pixels, y * stride, raw, row + 1, stride)
        }
        val idat = zlibStore(raw)
        val ihdr = ByteArray(13)
        ihdr[0] = ((w ushr 24) and 0xFF).toByte()
        ihdr[1] = ((w ushr 16) and 0xFF).toByte()
        ihdr[2] = ((w ushr 8) and 0xFF).toByte()
        ihdr[3] = (w and 0xFF).toByte()
        ihdr[4] = ((h ushr 24) and 0xFF).toByte()
        ihdr[5] = ((h ushr 16) and 0xFF).toByte()
        ihdr[6] = ((h ushr 8) and 0xFF).toByte()
        ihdr[7] = (h and 0xFF).toByte()
        ihdr[8] = 8.toByte()
        ihdr[9] = (if (channels == 3) 2 else 6).toByte()
        ihdr[10] = 0.toByte()
        ihdr[11] = 0.toByte()
        ihdr[12] = 0.toByte()

        val png = ByteArrayOutputStream()
        png.write(byteArrayOf(0x89.toByte(), 'P'.code.toByte(), 'N'.code.toByte(), 'G'.code.toByte(),
            0x0D, 0x0A, 0x1A, 0x0A))
        writeChunk(png, "IHDR", ihdr)
        writeChunk(png, "IDAT", idat)
        writeChunk(png, "IEND", ByteArray(0))
        return try {
            File(name).writeBytes(png.toByteArray())
            true
        } catch (err: Exception) {
            false
        }
    }

    @JvmStatic
    fun zero_update(fb: ByteArray, pal: ByteArray? = null): Boolean {
        if (pal != null) palette = pal.copyOf()
        if (depth == 1 && palette == null) return false
        val outW = width * scale
        val outH = height * scale
        val channels = if (depth == 3) 3 else 4
        val pixels = ByteArray(outW * outH * channels)
        val palBytes = palette

        for (y in 0 until outH) {
            val sy = y / scale
            for (x in 0 until outW) {
                val sx = x / scale
                val dst = (y * outW + x) * channels
                if (depth == 1) {
                    val idx = fb[sy * width + sx].toInt() and 0xFF
                    pixels[dst + 0] = palBytes!![idx * 3 + 0]
                    pixels[dst + 1] = palBytes[idx * 3 + 1]
                    pixels[dst + 2] = palBytes[idx * 3 + 2]
                    pixels[dst + 3] = 255.toByte()
                } else if (depth == 3) {
                    val src = (sy * width + sx) * 3
                    pixels[dst + 0] = fb[src + 0]
                    pixels[dst + 1] = fb[src + 1]
                    pixels[dst + 2] = fb[src + 2]
                } else {
                    val src = (sy * width + sx) * 4
                    pixels[dst + 0] = fb[src + 0]
                    pixels[dst + 1] = fb[src + 1]
                    pixels[dst + 2] = fb[src + 2]
                    pixels[dst + 3] = fb[src + 3]
                }
            }
        }
        return writePng(filename, outW, outH, channels, pixels)
    }

    @JvmStatic
    fun zero_close() {
        palette = null
    }
}
