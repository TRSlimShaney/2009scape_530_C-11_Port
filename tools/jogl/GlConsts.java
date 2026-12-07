// Prints "<owner> <name> <type> <value>" for each "<Owner>.<NAME>" line of the input file, reading the
// constant from JOGL (tools/jogl/extract.sh puts jogl-all.jar and gluegen-rt.jar on the class path).
import java.nio.file.*;
import java.util.*;
public class GlConsts {
    public static void main(String[] a) throws Exception {
        for (String line : Files.readAllLines(Paths.get(a[0]))) {
            String[] p = line.trim().split(java.util.regex.Pattern.quote("."));
            Class<?> c = Class.forName("com.jogamp.opengl." + p[0]);
            java.lang.reflect.Field f = c.getField(p[1]);
            System.out.println(p[0] + " " + p[1] + " " + f.getType().getName() + " " + f.get(null));
        }
    }
}
