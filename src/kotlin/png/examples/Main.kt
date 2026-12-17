fun main() {
    val w = 320
    val h = 200
    val fb = ByteArray(w * h * 3)
    for (y in 0 until h) {
        for (x in 0 until w) {
            val i = (y * w + x) * 3
            fb[i + 0] = (x * 255 / (w - 1)).toByte()
            fb[i + 1] = (y * 255 / (h - 1)).toByte()
            fb[i + 2] = 64
        }
    }
    Zero.zero_open("gradient.png", w, h, 3, 1)
    Zero.zero_update(fb)
    Zero.zero_close()
}
