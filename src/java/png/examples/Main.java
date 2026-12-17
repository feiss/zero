public class Main {
    public static void main(String[] args) {
        int w = 320;
        int h = 200;
        byte[] fb = new byte[w * h * 3];
        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) {
                int i = (y * w + x) * 3;
                fb[i + 0] = (byte) (x * 255 / (w - 1));
                fb[i + 1] = (byte) (y * 255 / (h - 1));
                fb[i + 2] = 64;
            }
        }
        zero.zero_open("gradient.png", w, h, 3, 1);
        zero.zero_update(fb, null);
        zero.zero_close();
    }
}
