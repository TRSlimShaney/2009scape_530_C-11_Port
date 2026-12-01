// Golden-data oracle for the src/jvm shim.
// Regenerate:  java tools/java-oracle/JvmShimOracle.java > tests/golden/jvm_shim.txt
// tests/unit/test_jvm_shim.cpp prints the same lines in the same order and diffs them.
import java.util.Random;

public class JvmShimOracle {
    static final StringBuilder out = new StringBuilder();
    static void p(String s) { out.append(s).append('\n'); }

    static final int[] IV = {0, 1, -1, 2, 7, 31, 32, 33, 63, 64, 65, -33, Integer.MIN_VALUE, Integer.MAX_VALUE,
            Integer.MIN_VALUE + 1, 123456789, -987654321, 0x7f, 0x80, 0xff, 0x8000, 0xffff, 0x10000};
    static final long[] LV = {0L, 1L, -1L, 2L, 31L, 32L, 63L, 64L, 65L, -65L, Long.MIN_VALUE, Long.MAX_VALUE,
            Long.MIN_VALUE + 1, 0x123456789ABCDEFL, -0x0FEDCBA987654321L, 0xFFFFFFFFL, 0x80000000L, Integer.MIN_VALUE};
    static final long[] SEEDS = {0L, 1L, 42L, -1L, 0x123456789ABCDEFL, Long.MIN_VALUE, Long.MAX_VALUE, 0x5DEECE66DL};
    static final int[] BOUNDS = {1, 2, 3, 7, 10, 100, 128, 1000, 1 << 30, 0x40000001, 0x55555555, Integer.MAX_VALUE};
    static final double[] DV = {0.0, -0.0, 0.5, -0.5, 1.5, -1.5, 2147483647.0, 2147483647.5, 2147483648.0,
            -2147483648.0, -2147483648.5, -2147483649.0, 1e10, -1e10, 1e19, -1e19, 9.223372036854775807E18,
            -9.223372036854775808E18, Double.NaN, Double.POSITIVE_INFINITY, Double.NEGATIVE_INFINITY,
            Double.MIN_VALUE, 16777217.0, 3.9999999};
    static final String[] STRS = {"", "a", "hello", "RuneScape", "The quick brown fox jumps over the lazy dog",
            "héllo € 😀", "zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz"};

    public static void main(String[] args) throws Exception {
        p("# random");
        for (long seed : SEEDS) {
            Random r = new Random(seed);
            StringBuilder b = new StringBuilder("seed " + seed + ":");
            for (int i = 0; i < 4; i++) b.append(' ').append(r.nextInt());
            for (int bound : BOUNDS) for (int i = 0; i < 3; i++) b.append(' ').append(r.nextInt(bound));
            b.append(' ').append(r.nextLong());
            b.append(' ').append(r.nextBoolean() ? 1 : 0);
            b.append(' ').append(Float.floatToRawIntBits(r.nextFloat()));
            b.append(' ').append(Double.doubleToRawLongBits(r.nextDouble()));
            byte[] bytes = new byte[7];
            r.nextBytes(bytes);
            for (byte x : bytes) b.append(' ').append(x);
            r.setSeed(seed ^ 0x1234);
            b.append(' ').append(r.nextInt(1000));
            p(b.toString());
        }

        p("# hash");
        for (String s : STRS) p("hash " + s.length() + " " + s.hashCode());

        p("# int");
        for (int a : IV) for (int b : IV) {
            StringBuilder s = new StringBuilder("i " + a + " " + b + ":");
            s.append(' ').append(a + b).append(' ').append(a - b).append(' ').append(a * b);
            s.append(' ').append(b == 0 ? "x" : String.valueOf(a / b));
            s.append(' ').append(b == 0 ? "x" : String.valueOf(a % b));
            s.append(' ').append(a << b).append(' ').append(a >> b).append(' ').append(a >>> b);
            p(s.toString());
        }
        for (int a : IV) p("ic " + a + ": " + (-a) + " " + Math.abs(a) + " " + (byte) a + " " + (int) (char) a + " " + (short) a);

        p("# long");
        for (long a : LV) for (long b : LV) {
            StringBuilder s = new StringBuilder("l " + a + " " + b + ":");
            s.append(' ').append(a + b).append(' ').append(a - b).append(' ').append(a * b);
            s.append(' ').append(b == 0 ? "x" : String.valueOf(a / b));
            s.append(' ').append(b == 0 ? "x" : String.valueOf(a % b));
            int n = (int) b;
            s.append(' ').append(a << n).append(' ').append(a >> n).append(' ').append(a >>> n);
            p(s.toString());
        }
        for (long a : LV) p("lc " + a + ": " + (-a) + " " + Math.abs(a) + " " + (int) a
                + " " + Long.toString(a, 2) + " " + Long.toString(a, 16) + " " + Long.toString(a, 36));

        p("# float");
        for (double d : DV) {
            float f = (float) d;
            p("d " + Double.doubleToRawLongBits(d) + ": " + (int) d + " " + (long) d + " " + (int) f + " " + (long) f
                    + " " + Float.floatToRawIntBits(f));
        }

        System.out.print(out);
    }
}
