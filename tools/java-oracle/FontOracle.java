// World map font oracle: builds WorldMap's eight WorldMapFonts as Java does (AWT draws each glyph
// into an image) and writes their metrics and glyphs. The glyphs come from the system's Arial and
// the JDK's font scaler, so the golden only holds for the machine that wrote it.
//   java FontOracle.java <golden>
import java.awt.Canvas;
import java.awt.Font;
import java.awt.FontMetrics;
import java.awt.Frame;
import java.io.PrintStream;
import java.lang.reflect.Field;
import rt4.GameShell;
import rt4.WorldMapFont;

public class FontOracle {
    static final int[] SIZES = {11, 12, 14, 17, 19, 22, 26, 30};

    static Object field(WorldMapFont f, String name) throws Exception {
        Field field = WorldMapFont.class.getDeclaredField(name);
        field.setAccessible(true);
        return field.get(f);
    }

    public static void main(String[] args) throws Exception {
        Frame frame = new Frame();
        Canvas canvas = new Canvas();
        frame.add(canvas);
        frame.addNotify();  // createImage needs a peer; the frame is never shown
        GameShell.canvas = canvas;
        try (PrintStream out = new PrintStream(args[0], "UTF-8")) {
            out.print("indexes");
            for (int index : (int[]) field(null, "CHAR_INDEXES")) out.print(" " + index);
            out.print("\n");
            for (int size : SIZES) {
                FontMetrics m = canvas.getFontMetrics(new Font("Helvetica", Font.BOLD, size));
                WorldMapFont f = new WorldMapFont(size, true, canvas);
                out.print("font " + size + " ascent=" + m.getMaxAscent() + " descent=" + m.getMaxDescent() + " height=" + m.getHeight()
                        + " grayscale=" + field(f, "grayscale") + " bytes=" + ((byte[]) field(f, "data")).length + "\n");
                for (int i = 0; i < WorldMapFont.ALPHABET_SIZE; i++) {
                    byte[] d = (byte[]) field(f, "data");
                    int at = i * 9;
                    int w = d[at + 3], h = d[at + 4];
                    int src = d[at] * 16384 + d[at + 1] * 128 + d[at + 2];
                    out.print("glyph " + size + " " + (int) WorldMapFont.ALPHABET.charAt(i) + " w=" + w + " h=" + h + " x=" + d[at + 5] + " y=" + d[at + 6]
                            + " advance=" + d[at + 7] + " line=" + d[at + 8] + " ");
                    for (int y = 0; y < h; y++) {
                        if (y > 0) out.print("/");
                        for (int x = 0; x < w; x++) out.print(String.format("%02x", d[src++] & 0xFF));
                    }
                    out.print("\n");
                }
            }
        }
        System.exit(0);
    }
}
