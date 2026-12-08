// java2cpp: skeleton generator for the rt4 C++11 port (PORTING_PLAN.md section 5).
//
//   tools/java2cpp/run.sh            (or run.cmd)  -- fetches nothing, just runs this
//   java -cp tools/java2cpp/lib/javaparser-core-3.28.2.jar tools/java2cpp/Java2Cpp.java \
//        <java package dir> <out dir> [--force]
//
// For each class of the rt4 package it writes rt4/<Class>.h and rt4/<Class>.cpp:
//   * class declaration, bases, fields, constructors, methods, @OriginalMember comments;
//   * constant initializers evaluated here, with Java's own arithmetic, and emitted as literals;
//   * array/object allocations in initializers translated (into clinit() or member initializers);
//   * trivial bodies (empty, getters, setters, field-assigning constructors) translated;
//   * every other body a stub that throws NotPorted, with the original Java kept as a comment.
// It also writes gen/JavaExternals.h (placeholders for JDK/JOGL/plugin types),
// gen/StaticInit.cpp (clinitAll) and a report of renames and unsupported constructs.
//
// Existing rt4/*.h|cpp files are never overwritten unless --force is given: once a
// file is hand-ported, the generator leaves it alone.

import com.github.javaparser.ParserConfiguration;
import com.github.javaparser.StaticJavaParser;
import com.github.javaparser.ast.CompilationUnit;
import com.github.javaparser.ast.ImportDeclaration;
import com.github.javaparser.ast.Modifier;
import com.github.javaparser.ast.ArrayCreationLevel;
import com.github.javaparser.ast.Node;
import com.github.javaparser.ast.NodeList;
import com.github.javaparser.ast.body.*;
import com.github.javaparser.ast.expr.*;
import com.github.javaparser.ast.stmt.*;
import com.github.javaparser.ast.type.*;

import java.io.IOException;
import java.math.BigInteger;
import java.nio.charset.StandardCharsets;
import java.io.UncheckedIOException;
import java.nio.file.*;
import java.util.*;
import java.util.regex.Matcher;
import java.util.regex.Pattern;
import java.util.stream.Collectors;

public class Java2Cpp {

    // ======================================================================
    // Model
    // ======================================================================

    static final class TypeInfo {
        String javaName;            // "ObjType" or "ObjType.Opcodes"
        String simpleName;          // "Opcodes"
        String cppName;             // "ObjType::Opcodes"
        String fileBase;            // top-level class name (file name)
        ClassOrInterfaceDeclaration decl;
        FileCtx file;
        TypeInfo outer;
        List<TypeInfo> nested = new ArrayList<>();
        boolean isInterface, isAbstract;
        Ref superRef;               // resolved superclass (null: none)
        List<Ref> interfaces = new ArrayList<>();
        boolean virtualJObject;     // derive "public virtual jvm::JObject"
        boolean needsUninit;        // gets an explicit X(jvm::Uninit) constructor
        boolean cppHasDefaultCtor;  // after generation planning
        Map<String, String> fieldRenames = new LinkedHashMap<>();
        Map<String, String> methodRenames = new LinkedHashMap<>();
        List<FieldInfo> fields = new ArrayList<>();
        List<MethodInfo> methods = new ArrayList<>();
        List<CtorInfo> ctors = new ArrayList<>();
        List<Node> staticInitOrder = new ArrayList<>();  // FieldInfo nodes and static blocks, textual order
        String originalClass;
        boolean hasSyncInstance, hasSyncStatic;
        String txClinit;            // --translate: translated static initializer, or null

        TypeInfo superType() { return superRef != null ? superRef.rt4 : null; }
    }

    static final class FieldInfo {
        TypeInfo owner;
        String javaName, cppName;
        Type type;
        Expression init;
        boolean isStatic, isFinal, isVolatile;
        String original;
        FieldDeclaration decl;
        VariableDeclarator var;
        // planning results
        Object constValue;          // evaluated constant, already converted to the field type
        boolean constEvaluated;
        String memberInit;          // NSDMI / static definition value, or null
        String ctorInit;            // instance: allocation assigned at the start of each constructor
        String clinitExpr;          // static: expression assigned in clinit()
        boolean pending;            // initializer not translated
    }

    static final class MethodInfo {
        TypeInfo owner;
        MethodDeclaration decl;
        String javaName, cppName;
        boolean isStatic, isAbstract, isPrivate, isFinal, isSync, isNative;
        List<String> paramTypes = new ArrayList<>();
        List<String> paramNames = new ArrayList<>();
        List<String> javaParamNames = new ArrayList<>();
        String returnType;
        String original;
        boolean isVirtual, isOverride;
        String coveriantNote;
        String autoBody;            // translated body, or null for a stub
        String txBody;              // --translate: whole translated body (indented lines), or null
    }

    static final class CtorInfo {
        TypeInfo owner;
        ConstructorDeclaration decl;    // null for a synthesized default ctor
        List<String> paramTypes = new ArrayList<>();
        List<String> paramNames = new ArrayList<>();
        List<String> javaParamNames = new ArrayList<>();
        String original;
        String autoInit;            // translated mem-initializer list (without ':'), or null
        String autoBody;            // translated body, or null for a stub
        String txBody;              // --translate: whole translated body (indented lines), or null
    }

    // A resolved type reference.
    static final class Ref {
        TypeInfo rt4;               // an rt4 class/interface
        String ext;                 // fully qualified JDK/other class name
        boolean string, object;
        static Ref ofRt4(TypeInfo t) { Ref r = new Ref(); r.rt4 = t; return r; }
        static Ref ofExt(String fq) { Ref r = new Ref(); r.ext = fq; return r; }
    }

    static final class FileCtx {
        Path path;
        CompilationUnit cu;
        List<String> lines;
        Map<String, String> singleImports = new HashMap<>();  // simple -> fq
        List<String> onDemand = new ArrayList<>();            // package names
        String base;
        int module;                 // index of the input directory; sees modules >= its own
    }

    // A module sees its own classes and those of the directories listed after it
    // (its dependencies): client sees signlink, signlink sees only itself.
    static boolean visible(TypeInfo t, FileCtx from) { return t.file.module >= from.module; }
    static boolean visibleTop(String n, FileCtx from) { return topLevel.containsKey(n) && visible(topLevel.get(n), from); }

    // ======================================================================
    // State
    // ======================================================================

    static final Map<String, TypeInfo> types = new LinkedHashMap<>();       // javaName -> info
    static final Map<String, TypeInfo> topLevel = new TreeMap<>();          // simple -> info
    static Path apiFile;
    static final TreeSet<String> externals = new TreeSet<>();               // fq names
    static final List<String> report = new ArrayList<>();
    static final List<String> renameRows = new ArrayList<>();
    static final Map<String, Integer> stats = new TreeMap<>();

    static void stat(String k) { stats.merge(k, 1, Integer::sum); }
    static void note(String s) { report.add(s); }

    // ======================================================================
    // Names
    // ======================================================================

    static final Set<String> CPP_RESERVED = new HashSet<>(Arrays.asList(
            // C++11 keywords and alternative tokens that are not Java keywords
            "alignas", "alignof", "and", "and_eq", "asm", "auto", "bitand", "bitor", "bool", "compl",
            "const_cast", "constexpr", "decltype", "delete", "dynamic_cast", "explicit", "export", "extern",
            "friend", "inline", "mutable", "namespace", "noexcept", "not", "not_eq", "nullptr", "operator",
            "or", "or_eq", "register", "reinterpret_cast", "signed", "sizeof", "static_assert", "static_cast",
            "struct", "template", "thread_local", "typedef", "typeid", "typename", "union", "unsigned", "using",
            "virtual", "wchar_t", "xor", "xor_eq", "char16_t", "char32_t", "override", "final",
            // macros and names that system headers like to define
            "NULL", "EOF", "errno", "assert", "stdin", "stdout", "stderr", "min", "max", "near", "far",
            "small", "interface", "ERROR", "DELETE", "IN", "OUT", "OPTIONAL", "CONST", "VOID", "TRUE", "FALSE",
            "BOOL", "BYTE", "WORD", "DWORD", "CHAR", "INT", "LONG", "SHORT", "FLOAT", "DOUBLE", "PASCAL",
            "CALLBACK", "WINAPI", "TRANSPARENT", "OPAQUE", "RGB", "INFINITY", "NAN", "M_PI", "PI",
            "major", "minor", "unix", "linux", "main", "signal", "abs", "random", "time", "clock",
            // our own identifiers
            "jvm", "rt4", "jext", "monitor", "classMonitor", "clinit"));

    static String safeName(String n) {
        String r = n;
        while (CPP_RESERVED.contains(r) || topLevel.containsKey(r) || r.contains("__") || r.startsWith("_")) r = r + "_";
        return r;
    }

    // ======================================================================
    // Entry
    // ======================================================================

    public static void main(String[] args) throws Exception {
        List<String> pos = new ArrayList<>();
        for (String a : args) if (!a.startsWith("--")) pos.add(a);
        if (pos.size() < 2) {
            System.err.println("usage: Java2Cpp <java package dir>... <out dir> [--force]");
            System.exit(2);
        }
        Path out = Paths.get(pos.get(pos.size() - 1));
        boolean force = Arrays.asList(args).contains("--force");
        refresh = Arrays.asList(args).contains("--refresh");
        for (String a : args) {
            if (a.startsWith("--translate=")) translateClasses.addAll(Arrays.asList(a.substring(12).split(",")));
            if (a.equals("--translate-all")) translateAll = true;
        }
        // classes translated so far: kept in sync with the sources by being re-translated every run
        Path tlist = Paths.get(System.getProperty("java2cpp.translateList", "tools/java2cpp/translate.txt"));
        if (Files.exists(tlist))
            for (String l : Files.readAllLines(tlist, StandardCharsets.UTF_8)) {
                l = l.replaceAll("#.*", "").trim();
                if (l.equals("*")) translateAll = true;
                else if (!l.isEmpty()) translateClasses.add(l);
            }

        StaticJavaParser.getParserConfiguration().setLanguageLevel(ParserConfiguration.LanguageLevel.JAVA_17);
        apiFile = Paths.get(System.getProperty("java2cpp.api", "tools/java2cpp/jdk-api.txt"));

        List<Path> files = new ArrayList<>();
        Map<Path, Integer> moduleOf = new HashMap<>();
        List<String> dirs = pos.subList(0, pos.size() - 1);
        for (int mi = 0; mi < dirs.size(); mi++) {
            try (java.util.stream.Stream<Path> s = Files.list(Paths.get(dirs.get(mi)))) {
                for (Path f : s.filter(p -> p.toString().endsWith(".java")).sorted().collect(Collectors.toList())) {
                    files.add(f);
                    moduleOf.put(f, mi);
                }
            }
        }
        // pass 1: parse and register types
        for (Path f : files) {
            FileCtx fc = new FileCtx();
            fc.path = f;
            fc.cu = StaticJavaParser.parse(f);
            fc.lines = Files.readAllLines(f, StandardCharsets.UTF_8);
            fc.base = f.getFileName().toString().replace(".java", "");
            fc.module = moduleOf.get(f);
            for (ImportDeclaration im : fc.cu.getImports()) {
                if (im.isStatic()) continue;
                String n = im.getNameAsString();
                if (n.startsWith("org.openrs2.deob")) continue;
                if (im.isAsterisk()) fc.onDemand.add(n);
                else fc.singleImports.put(n.substring(n.lastIndexOf('.') + 1), n);
            }
            for (TypeDeclaration<?> td : fc.cu.getTypes()) {
                if (!(td instanceof ClassOrInterfaceDeclaration)) {
                    note("UNSUPPORTED top-level " + td.getClass().getSimpleName() + " " + td.getNameAsString());
                    continue;
                }
                register((ClassOrInterfaceDeclaration) td, null, fc);
            }
        }
        loadApi(apiFile);   // after pass 1: entries may name rt4 types
        // pass 2: resolve hierarchy
        for (TypeInfo t : types.values()) resolveHierarchy(t);
        planVirtualBases();
        // pass 3: members (needs all types for type mapping)
        for (TypeInfo t : types.values()) collectMembers(t);
        planRenames();
        for (TypeInfo t : types.values()) planSignatures(t);
        for (TypeInfo t : types.values()) planOverrides(t);
        for (TypeInfo t : types.values()) planInitializers(t);
        for (TypeInfo t : types.values()) planBodies(t);
        planUninit();
        for (TypeInfo t : topLevel.values()) if (translating(t)) retranslate.add(t.simpleName);
        for (TypeInfo t : types.values()) if (translating(t) && needsClinit(t)) t.txClinit = translateClinit(t);

        // emit
        Path rt4Dir = out.resolve("rt4");
        Path genDir = rt4Dir.resolve("gen");
        Files.createDirectories(genDir);
        int written = 0, kept = 0;
        for (TypeInfo t : topLevel.values()) {
            String h = emitHeader(t);
            String c = emitSource(t);
            if (writeIfAllowed(rt4Dir.resolve(t.simpleName + ".h"), h, force)) written++; else kept++;
            if (writeIfAllowed(rt4Dir.resolve(t.simpleName + ".cpp"), c, force)) written++; else kept++;
        }
        write(genDir.resolve("JavaExternals.h"), emitExternals());
        write(genDir.resolve("StaticInit.cpp"), emitStaticInit());
        Path toolDir = Paths.get(System.getProperty("java2cpp.reportDir", "tools/java2cpp"));
        Files.createDirectories(toolDir);
        write(toolDir.resolve("report.md"), emitReport());
        write(toolDir.resolve("renames.tsv"), "class\tkind\tjava\tcpp\n" + String.join("\n", renameRows) + "\n");
        Path ledger = Paths.get(System.getProperty("java2cpp.ledger", "PORTING_STATUS.md"));
        if (!Files.exists(ledger)) write(ledger, emitLedger());

        System.out.println("java2cpp: " + topLevel.size() + " classes, " + types.size() + " types; "
                + written + " files written, " + kept + " kept (already present; use --force)");
        for (Map.Entry<String, Integer> e : stats.entrySet()) System.out.println("  " + e.getKey() + ": " + e.getValue());
    }

    static void register(ClassOrInterfaceDeclaration d, TypeInfo outer, FileCtx fc) {
        TypeInfo t = new TypeInfo();
        t.decl = d;
        t.file = fc;
        t.outer = outer;
        t.simpleName = d.getNameAsString();
        t.javaName = outer == null ? t.simpleName : outer.javaName + "." + t.simpleName;
        t.cppName = outer == null ? t.simpleName : outer.cppName + "::" + t.simpleName;
        t.fileBase = fc.base;
        t.isInterface = d.isInterface();
        t.isAbstract = d.isAbstract() || d.isInterface();
        t.originalClass = annotationSingle(d, "OriginalClass");
        types.put(t.javaName, t);
        if (outer == null) topLevel.put(t.simpleName, t);
        else outer.nested.add(t);
        for (BodyDeclaration<?> m : d.getMembers()) {
            if (m instanceof ClassOrInterfaceDeclaration) register((ClassOrInterfaceDeclaration) m, t, fc);
            else if (m instanceof TypeDeclaration) note("UNSUPPORTED nested " + m.getClass().getSimpleName() + " in " + t.javaName);
        }
        if (outer != null && !((ClassOrInterfaceDeclaration) d).isStatic() && !d.isInterface())
            note("UNSUPPORTED inner (non-static) class " + t.javaName + " (emitted as static nested)");
    }

    // ======================================================================
    // Type resolution
    // ======================================================================

    static final Set<String> JAVA_LANG = new HashSet<>(Arrays.asList(
            "Object", "String", "Thread", "Runnable", "Math", "StrictMath", "Integer", "Long", "Short", "Byte",
            "Character", "Boolean", "Float", "Double", "Number", "Void", "System", "Runtime", "Class", "ClassLoader",
            "Exception", "RuntimeException", "Throwable", "Error", "OutOfMemoryError", "ThreadDeath",
            "NullPointerException", "ArrayIndexOutOfBoundsException", "IndexOutOfBoundsException",
            "IllegalArgumentException", "IllegalStateException", "InterruptedException", "SecurityException",
            "ClassNotFoundException", "NoSuchMethodException", "NoSuchFieldException", "IllegalAccessException",
            "StringBuilder", "StringBuffer", "Iterable", "Comparable", "Cloneable", "Process",
            "StackTraceElement", "CharSequence", "NumberFormatException", "ArithmeticException",
            "UnsupportedOperationException", "ClassCastException", "LinkageError", "NoClassDefFoundError"));

    static final Map<String, String> ON_DEMAND_HINTS = new HashMap<>();
    static {
        for (String n : "File InputStream OutputStream IOException EOFException RandomAccessFile DataInputStream DataOutputStream FileInputStream FileOutputStream BufferedReader BufferedWriter FileReader FileWriter InputStreamReader FileNotFoundException ByteArrayOutputStream ByteArrayInputStream PrintStream PrintWriter Reader Writer Serializable".split(" "))
            ON_DEMAND_HINTS.put(n, "java.io");
        for (String n : "KeyEvent MouseEvent FocusEvent WindowEvent MouseWheelEvent ComponentEvent InputEvent KeyListener MouseListener MouseMotionListener FocusListener WindowListener MouseWheelListener ComponentListener WindowAdapter KeyAdapter MouseAdapter".split(" "))
            ON_DEMAND_HINTS.put(n, "java.awt.event");
        for (String n : "BufferedImage ImageProducer ImageObserver ImageConsumer ColorModel DirectColorModel IndexColorModel PixelGrabber Raster WritableRaster DataBuffer DataBufferInt MemoryImageSource VolatileImage".split(" "))
            ON_DEMAND_HINTS.put(n, "java.awt.image");
        for (String n : "Canvas Frame Graphics Graphics2D Container Insets Rectangle Image Shape GraphicsDevice GraphicsEnvironment GraphicsConfiguration Color Dimension Toolkit Cursor Point Font FontMetrics Window Component Event Robot MediaTracker Dialog Label Panel AWTEvent AWTException HeadlessException RenderingHints".split(" "))
            ON_DEMAND_HINTS.put(n, "java.awt");
        ON_DEMAND_HINTS.put("ActionEvent", "java.awt.event");
        ON_DEMAND_HINTS.put("ActionListener", "java.awt.event");
        for (String n : "JFrame JPanel JComponent SwingUtilities JOptionPane JLabel JButton".split(" "))
            ON_DEMAND_HINTS.put(n, "javax.swing");
        for (String n : "GL GL2 GL2ES1 GL2ES2 GL2GL3 GL3 GLProfile GLCapabilities GLCapabilitiesImmutable GLDrawable GLContext GLDrawableFactory GLException GLAutoDrawable GLAnimatorControl".split(" "))
            ON_DEMAND_HINTS.put(n, "com.jogamp.opengl");
    }

    static Ref resolve(ClassOrInterfaceType ct, TypeInfo ctx) {
        // fully qualified or nested reference
        if (ct.getScope().isPresent()) {
            String full = ct.getScope().get().asString() + "." + ct.getNameAsString();
            String first = full.substring(0, full.indexOf('.'));
            if (Character.isLowerCase(first.charAt(0))) {
                if (full.startsWith("rt4.")) {
                    TypeInfo t = types.get(full.substring(4));
                    if (t != null) return Ref.ofRt4(t);
                }
                return ext(full);
            }
            // Outer.Inner
            Ref outerRef = resolveSimple(first, ctx);
            if (outerRef != null && outerRef.rt4 != null) {
                TypeInfo t = types.get(outerRef.rt4.javaName + full.substring(first.length()));
                if (t != null) return Ref.ofRt4(t);
            }
            if (outerRef != null && outerRef.ext != null) return ext(outerRef.ext + full.substring(first.length()));
            return ext("unresolved." + full);
        }
        Ref r = resolveSimple(ct.getNameAsString(), ctx);
        if (ct.getTypeArguments().isPresent()) note("GENERIC type argument dropped: " + ct + " in " + ctx.javaName);
        return r;
    }

    static Ref resolveSimple(String n, TypeInfo ctx) {
        // nested types visible from ctx (own, outer's, inherited)
        for (TypeInfo t = ctx; t != null; t = t.outer) {
            if (t.simpleName.equals(n)) return Ref.ofRt4(t);
            for (TypeInfo nt : t.nested) if (nt.simpleName.equals(n)) return Ref.ofRt4(nt);
        }
        FileCtx fc = ctx.file;
        String single = fc.singleImports.get(n);
        if (single != null) {
            if (single.startsWith("rt4.") && types.containsKey(single.substring(4))) return Ref.ofRt4(types.get(single.substring(4)));
            return ext(single);
        }
        if (visibleTop(n, ctx.file)) return Ref.ofRt4(topLevel.get(n));
        if (n.equals("String")) { Ref r = new Ref(); r.string = true; return r; }
        if (n.equals("Object")) { Ref r = new Ref(); r.object = true; return r; }
        String hinted = ON_DEMAND_HINTS.get(n);
        if (hinted != null && fc.onDemand.contains(hinted)) return ext(hinted + "." + n);
        if (JAVA_LANG.contains(n)) return ext("java.lang." + n);
        if (fc.onDemand.size() >= 1) {
            String pkg = fc.onDemand.get(0);
            if (fc.onDemand.size() > 1) note("GUESSED package of '" + n + "' in " + fc.base + ".java as " + pkg);
            return ext(pkg + "." + n);
        }
        note("UNRESOLVED type '" + n + "' in " + fc.base + ".java");
        return ext("unresolved." + n);
    }

    // JDK types with a jvm:: replacement
    static final Map<String, String> JDK_MAP = new HashMap<>();
    static {
        JDK_MAP.put("java.util.Random", "jvm::JRandom");
        JDK_MAP.put("java.io.File", "jvm::File");
        JDK_MAP.put("java.io.RandomAccessFile", "jvm::RandomAccessFile");
        JDK_MAP.put("java.util.zip.Inflater", "jvm::Inflater");
        JDK_MAP.put("java.lang.Integer", "jvm::JInteger");   // boxed script arguments
    }

    static Ref ext(String fq) {
        if (!JDK_MAP.containsKey(fq)) externals.add(fq);
        return Ref.ofExt(fq);
    }

    static String extCpp(String fq) { return "jext::" + fq.replace('.', '_').replace('$', '_'); }

    // Java type -> C++ type
    static String cppType(Type t, TypeInfo ctx) {
        if (t instanceof PrimitiveType) {
            switch (((PrimitiveType) t).getType()) {
                case BOOLEAN: return "jboolean";
                case BYTE: return "jbyte";
                case CHAR: return "jchar";
                case SHORT: return "jshort";
                case INT: return "jint";
                case LONG: return "jlong";
                case FLOAT: return "jfloat";
                case DOUBLE: return "jdouble";
            }
        }
        if (t instanceof VoidType) return "void";
        if (t instanceof ArrayType) {
            String c = cppType(((ArrayType) t).getComponentType(), ctx);
            return "jvm::JArray<" + c + (c.endsWith(">") ? " >" : ">");
        }
        if (t instanceof ClassOrInterfaceType) return cppRef(resolve((ClassOrInterfaceType) t, ctx), ctx);
        note("UNSUPPORTED type " + t + " in " + ctx.javaName);
        return "/*?" + t + "*/ void*";
    }

    static String cppRef(Ref r, TypeInfo ctx) {
        if (r.string) return "jvm::String";
        if (r.object) return "jvm::Ref<jvm::JObject>";
        if (r.rt4 != null) return "jvm::Ref<" + r.rt4.cppName + ">";
        if (JDK_MAP.containsKey(r.ext)) return "jvm::Ref<" + JDK_MAP.get(r.ext) + ">";
        return "jvm::Ref<" + extCpp(r.ext) + ">";
    }

    // Collect the rt4 types a Java type mentions (for forward declarations).
    static void rt4TypesIn(Type t, TypeInfo ctx, Set<TypeInfo> out) {
        if (t instanceof ArrayType) rt4TypesIn(((ArrayType) t).getComponentType(), ctx, out);
        else if (t instanceof ClassOrInterfaceType) {
            Ref r = resolve((ClassOrInterfaceType) t, ctx);
            if (r.rt4 != null) out.add(r.rt4);
        }
    }

    static boolean usesExternals(Type t, TypeInfo ctx) {
        if (t instanceof ArrayType) return usesExternals(((ArrayType) t).getComponentType(), ctx);
        if (t instanceof ClassOrInterfaceType) return resolve((ClassOrInterfaceType) t, ctx).ext != null;
        return false;
    }

    // ======================================================================
    // Hierarchy
    // ======================================================================

    static void resolveHierarchy(TypeInfo t) {
        ClassOrInterfaceDeclaration d = t.decl;
        if (t.isInterface) {
            for (ClassOrInterfaceType e : d.getExtendedTypes()) t.interfaces.add(resolve(e, t));
        } else {
            if (d.getExtendedTypes().isNonEmpty()) t.superRef = resolve(d.getExtendedTypes().get(0), t);
            for (ClassOrInterfaceType e : d.getImplementedTypes()) t.interfaces.add(resolve(e, t));
        }
    }

    static List<TypeInfo> rt4Ancestors(TypeInfo t) {  // supers and interfaces, nearest first
        List<TypeInfo> out = new ArrayList<>();
        Deque<TypeInfo> q = new ArrayDeque<>();
        q.add(t);
        while (!q.isEmpty()) {
            TypeInfo c = q.poll();
            if (c != t) out.add(c);
            if (c.superType() != null) q.add(c.superType());
            for (Ref r : c.interfaces) if (r.rt4 != null) q.add(r.rt4);
        }
        return out;
    }

    static TypeInfo rootClass(TypeInfo t) {
        while (t.superType() != null) t = t.superType();
        return t;
    }

    static void planVirtualBases() {
        for (TypeInfo t : types.values()) {
            if (t.isInterface) t.virtualJObject = true;
        }
        for (TypeInfo t : types.values()) {
            int bases = (t.superRef != null ? 1 : 0) + t.interfaces.size();
            if (bases >= 2) {
                TypeInfo root = t.superType() != null ? rootClass(t.superType()) : null;
                if (root != null && root.superRef == null) root.virtualJObject = true;
            }
        }
    }

    // ======================================================================
    // Members
    // ======================================================================

    static void collectMembers(TypeInfo t) {
        for (BodyDeclaration<?> m : t.decl.getMembers()) {
            if (m instanceof FieldDeclaration) {
                FieldDeclaration fd = (FieldDeclaration) m;
                for (VariableDeclarator v : fd.getVariables()) {
                    FieldInfo f = new FieldInfo();
                    f.owner = t;
                    f.decl = fd;
                    f.var = v;
                    f.javaName = v.getNameAsString();
                    f.type = v.getType();
                    f.init = v.getInitializer().orElse(null);
                    f.isStatic = fd.isStatic() || t.isInterface;
                    f.isFinal = fd.isFinal() || t.isInterface;
                    f.isVolatile = fd.hasModifier(Modifier.Keyword.VOLATILE);
                    f.original = originalMember(fd);
                    t.fields.add(f);
                    if (f.isStatic && f.init != null) t.staticInitOrder.add(v);
                }
            } else if (m instanceof MethodDeclaration) {
                MethodDeclaration md = (MethodDeclaration) m;
                MethodInfo mi = new MethodInfo();
                mi.owner = t;
                mi.decl = md;
                mi.javaName = md.getNameAsString();
                mi.isStatic = md.isStatic();
                mi.isAbstract = md.isAbstract() || (t.isInterface && !md.isStatic() && !md.isDefault() && !md.getBody().isPresent());
                mi.isPrivate = md.isPrivate();
                mi.isFinal = md.isFinal();
                mi.isSync = md.isSynchronized();
                mi.isNative = md.isNative();
                mi.original = originalMember(md);
                if (md.isDefault()) note("UNSUPPORTED default method " + t.javaName + "." + mi.javaName);
                if (mi.isSync) { if (mi.isStatic) t.hasSyncStatic = true; else t.hasSyncInstance = true; }
                t.methods.add(mi);
            } else if (m instanceof ConstructorDeclaration) {
                ConstructorDeclaration cd = (ConstructorDeclaration) m;
                CtorInfo ci = new CtorInfo();
                ci.owner = t;
                ci.decl = cd;
                ci.original = originalMember(cd);
                t.ctors.add(ci);
            } else if (m instanceof InitializerDeclaration) {
                InitializerDeclaration id = (InitializerDeclaration) m;
                if (id.isStatic()) t.staticInitOrder.add(id);
                else note("UNSUPPORTED instance initializer block in " + t.javaName + " (folded into constructor stubs)");
            }
        }
        checkAnonymousAndLambdas(t);
    }

    static void checkAnonymousAndLambdas(TypeInfo t) {
        if (t.outer != null) return;
        for (ObjectCreationExpr oce : t.decl.findAll(ObjectCreationExpr.class))
            if (oce.getAnonymousClassBody().isPresent())
                note("ANONYMOUS class `new " + oce.getType() + "() {...}` in " + t.javaName + " (line " + line(oce) + "): port by hand");
        for (LambdaExpr le : t.decl.findAll(LambdaExpr.class))
            note("LAMBDA in " + t.javaName + " (line " + line(le) + "): port by hand");
        for (LocalClassDeclarationStmt lc : t.decl.findAll(LocalClassDeclarationStmt.class))
            note("LOCAL class in " + t.javaName + " (line " + line(lc) + "): port by hand");
    }

    static int line(Node n) { return n.getBegin().map(p -> p.line).orElse(-1); }

    // Rename members whose Java names cannot be used as-is in C++.
    static void planRenames() {
        // method names visible along each hierarchy (ancestors + descendants), for field/method clashes
        Map<TypeInfo, Set<String>> hierMethods = new HashMap<>();
        for (TypeInfo t : types.values()) {
            Set<String> s = new HashSet<>();
            for (MethodInfo m : t.methods) s.add(m.javaName);
            for (TypeInfo a : rt4Ancestors(t)) for (MethodInfo m : a.methods) s.add(m.javaName);
            hierMethods.put(t, s);
        }
        for (TypeInfo t : types.values()) {               // add descendants' methods
            for (TypeInfo a : rt4Ancestors(t)) hierMethods.get(a).addAll(hierMethods.get(t));
        }
        Set<String> nestedNames = new HashSet<>();
        for (TypeInfo t : types.values()) if (t.outer != null) nestedNames.add(t.simpleName);

        for (TypeInfo t : types.values()) {
            for (MethodInfo m : t.methods) {
                String n = safeName(m.javaName);
                if (n.equals(t.simpleName) || nestedNames.contains(n)) n = n + "_";
                m.cppName = n;
                if (!n.equals(m.javaName)) {
                    t.methodRenames.put(m.javaName, n);
                }
            }
            for (FieldInfo f : t.fields) {
                String n = safeName(f.javaName);
                while (hierMethods.get(t).contains(n) || n.equals(t.simpleName) || nestedNames.contains(n)) n = n + "_";
                f.cppName = n;
                if (!n.equals(f.javaName)) t.fieldRenames.put(f.javaName, n);
            }
        }
        // a method renamed in one class must keep the same name in every override
        boolean changed = true;
        while (changed) {
            changed = false;
            for (TypeInfo t : types.values())
                for (MethodInfo m : t.methods)
                    for (TypeInfo a : rt4Ancestors(t))
                        for (MethodInfo am : a.methods)
                            if (am.javaName.equals(m.javaName) && !am.cppName.equals(m.cppName)) {
                                String n = am.cppName.length() > m.cppName.length() ? am.cppName : m.cppName;
                                am.cppName = n; m.cppName = n; changed = true;
                            }
        }
        for (TypeInfo t : types.values()) {
            for (FieldInfo f : t.fields)
                if (!f.cppName.equals(f.javaName)) renameRows.add(t.javaName + "\tfield\t" + f.javaName + "\t" + f.cppName);
            Set<String> seen = new HashSet<>();
            for (MethodInfo m : t.methods)
                if (!m.cppName.equals(m.javaName) && seen.add(m.javaName)) {
                    t.methodRenames.put(m.javaName, m.cppName);
                    renameRows.add(t.javaName + "\tmethod\t" + m.javaName + "\t" + m.cppName);
                }
        }
        stats.put("renamed members", renameRows.size());
    }

    static void planSignatures(TypeInfo t) {
        for (MethodInfo m : t.methods) {
            m.returnType = cppType(m.decl.getType(), t);
            for (Parameter p : m.decl.getParameters()) addParam(p, t, m.paramTypes, m.paramNames, m.javaParamNames);
        }
        for (CtorInfo c : t.ctors)
            for (Parameter p : c.decl.getParameters()) addParam(p, t, c.paramTypes, c.paramNames, c.javaParamNames);
    }

    static void addParam(Parameter p, TypeInfo t, List<String> types, List<String> names, List<String> javaNames) {
        Type ty = p.getType();
        String ct = cppType(ty, t);
        if (p.isVarArgs()) ct = "jvm::JArray<" + ct + (ct.endsWith(">") ? " >" : ">");
        types.add(ct);
        String n = safeName(p.getNameAsString());
        names.add(n);
        javaNames.add(p.getNameAsString());
    }

    static void planOverrides(TypeInfo t) {
        for (MethodInfo m : t.methods) {
            if (m.isStatic || m.isPrivate) continue;
            MethodInfo base = null;
            for (TypeInfo a : rt4Ancestors(t)) {
                for (MethodInfo am : a.methods)
                    if (!am.isStatic && !am.isPrivate && am.cppName.equals(m.cppName) && am.paramTypes.equals(m.paramTypes)) { base = am; break; }
                if (base != null) break;
            }
            m.isOverride = base != null;
            m.isVirtual = m.isAbstract || m.isOverride || !m.isFinal || t.isInterface;
            if (base != null && !base.returnType.equals(m.returnType)) {
                m.coveriantNote = "Java returns " + m.returnType + " (covariant); C++ keeps the base type";
                note("COVARIANT return " + t.javaName + "." + m.javaName + ": " + m.returnType + " -> " + base.returnType);
                m.returnType = base.returnType;
            }
        }
        // C++ name hiding: interface methods implemented only by an inherited method
        if (!t.isInterface && !t.isAbstract) {
            for (Ref ir : t.interfaces) {
                if (ir.rt4 == null) continue;
                for (MethodInfo im : ir.rt4.methods) {
                    if (!im.isAbstract) continue;
                    boolean own = false;
                    for (MethodInfo m : t.methods) if (m.cppName.equals(im.cppName) && m.paramTypes.equals(im.paramTypes)) own = true;
                    if (!own) note("INHERITED interface implementation " + t.javaName + "." + im.javaName + ": add a forwarding override by hand");
                }
            }
        }
    }

    // ======================================================================
    // Constant evaluation (Java semantics, done by Java)
    // ======================================================================

    static final class NotConst extends Exception {
        NotConst(String why) { super(why, null, false, false); }
    }

    static Object eval(Expression e, TypeInfo ctx, Set<FieldInfo> visiting) throws NotConst {
        if (e instanceof EnclosedExpr) return eval(((EnclosedExpr) e).getInner(), ctx, visiting);
        if (e instanceof IntegerLiteralExpr) {
            Number n = ((IntegerLiteralExpr) e).asNumber();
            if (n instanceof Long) throw new NotConst("int literal 2147483648 outside unary minus");
            return n.intValue();
        }
        if (e instanceof LongLiteralExpr) {
            Number n = ((LongLiteralExpr) e).asNumber();
            if (n instanceof BigInteger) throw new NotConst("long literal 9223372036854775808 outside unary minus");
            return n.longValue();
        }
        if (e instanceof DoubleLiteralExpr) {
            String v = ((DoubleLiteralExpr) e).getValue().replace("_", "");
            char last = Character.toLowerCase(v.charAt(v.length() - 1));
            if (last == 'f') return Float.parseFloat(v);
            return Double.parseDouble(v);
        }
        if (e instanceof CharLiteralExpr) return ((CharLiteralExpr) e).asChar();
        if (e instanceof StringLiteralExpr) return ((StringLiteralExpr) e).asString();
        if (e instanceof BooleanLiteralExpr) return ((BooleanLiteralExpr) e).getValue();
        if (e instanceof UnaryExpr) {
            UnaryExpr u = (UnaryExpr) e;
            Expression inner = u.getExpression();
            if (u.getOperator() == UnaryExpr.Operator.MINUS) {
                if (inner instanceof IntegerLiteralExpr) return -((IntegerLiteralExpr) inner).asNumber().intValue();
                if (inner instanceof LongLiteralExpr) {
                    Number n = ((LongLiteralExpr) inner).asNumber();
                    return -n.longValue();   // BigInteger 2^63 -> longValue() == MIN, negated == MIN
                }
            }
            Object v = eval(inner, ctx, visiting);
            switch (u.getOperator()) {
                case PLUS: return promote(v);
                case MINUS: {
                    Object p = promote(v);
                    if (p instanceof Integer) return -(Integer) p;
                    if (p instanceof Long) return -(Long) p;
                    if (p instanceof Float) return -(Float) p;
                    if (p instanceof Double) return -(Double) p;
                    break;
                }
                case BITWISE_COMPLEMENT: {
                    Object p = promote(v);
                    if (p instanceof Integer) return ~(Integer) p;
                    if (p instanceof Long) return ~(Long) p;
                    break;
                }
                case LOGICAL_COMPLEMENT:
                    if (v instanceof Boolean) return !(Boolean) v;
                    break;
                default:
                    break;
            }
            throw new NotConst("unary " + u.getOperator());
        }
        if (e instanceof BinaryExpr) {
            BinaryExpr b = (BinaryExpr) e;
            Object l = eval(b.getLeft(), ctx, visiting);
            Object r = eval(b.getRight(), ctx, visiting);
            return binary(b.getOperator(), l, r);
        }
        if (e instanceof ConditionalExpr) {
            ConditionalExpr c = (ConditionalExpr) e;
            Object cond = eval(c.getCondition(), ctx, visiting);
            if (!(cond instanceof Boolean)) throw new NotConst("condition");
            Object a = eval(c.getThenExpr(), ctx, visiting), bb = eval(c.getElseExpr(), ctx, visiting);
            if (isNum(a) && isNum(bb)) {
                Object[] p = binaryPromote(a, bb);
                return (Boolean) cond ? p[0] : p[1];
            }
            return (Boolean) cond ? a : bb;
        }
        if (e instanceof CastExpr) {
            CastExpr c = (CastExpr) e;
            Object v = eval(c.getExpression(), ctx, visiting);
            if (c.getType() instanceof PrimitiveType) return castPrim(((PrimitiveType) c.getType()).getType(), v);
            if (c.getType().asString().equals("String") && v instanceof String) return v;
            throw new NotConst("reference cast");
        }
        if (e instanceof NameExpr) {
            FieldInfo f = lookupField(((NameExpr) e).getNameAsString(), ctx);
            if (f == null) throw new NotConst("name " + e);
            return fieldConst(f, visiting);
        }
        if (e instanceof FieldAccessExpr) {
            FieldAccessExpr fa = (FieldAccessExpr) e;
            String scope = fa.getScope().toString();
            String name = fa.getNameAsString();
            Object lib = libraryConstant(scope, name);
            if (lib != null) return lib;
            TypeInfo owner = typeByName(scope, ctx);
            if (owner == null) throw new NotConst("scope " + scope);
            FieldInfo f = lookupFieldIn(name, owner);
            if (f == null) throw new NotConst("field " + e);
            return fieldConst(f, visiting);
        }
        throw new NotConst(e.getClass().getSimpleName());
    }

    static Object fieldConst(FieldInfo f, Set<FieldInfo> visiting) throws NotConst {
        if (!f.isStatic || !f.isFinal || f.init == null) throw new NotConst("not a constant variable: " + f.javaName);
        if (!(f.type instanceof PrimitiveType) && !f.type.asString().equals("String"))
            throw new NotConst("not a constant type: " + f.javaName);
        if (!visiting.add(f)) throw new NotConst("cycle at " + f.javaName);
        try {
            Object v = eval(f.init, f.owner, visiting);
            return convertTo(f.type, v);
        } finally {
            visiting.remove(f);
        }
    }

    static FieldInfo lookupField(String name, TypeInfo ctx) {
        for (TypeInfo t = ctx; t != null; t = t.outer) {
            FieldInfo f = lookupFieldIn(name, t);
            if (f != null) return f;
        }
        return null;
    }

    static FieldInfo lookupFieldIn(String name, TypeInfo t) {
        for (FieldInfo f : t.fields) if (f.javaName.equals(name)) return f;
        for (TypeInfo a : rt4Ancestors(t)) for (FieldInfo f : a.fields) if (f.javaName.equals(name)) return f;
        return null;
    }

    static TypeInfo typeByName(String dotted, TypeInfo ctx) {
        if (dotted.startsWith("rt4.")) dotted = dotted.substring(4);
        String[] parts = dotted.split("\\.");
        Ref r;
        try { r = resolveSimpleQuiet(parts[0], ctx); } catch (RuntimeException ex) { return null; }
        if (r == null || r.rt4 == null) return null;
        TypeInfo t = r.rt4;
        for (int i = 1; i < parts.length; i++) {
            t = types.get(t.javaName + "." + parts[i]);
            if (t == null) return null;
        }
        return t;
    }

    static Ref resolveSimpleQuiet(String n, TypeInfo ctx) {
        if (!Character.isUpperCase(n.charAt(0)) && !visibleTop(n, ctx.file)) return null;
        for (TypeInfo t = ctx; t != null; t = t.outer) {
            if (t.simpleName.equals(n)) return Ref.ofRt4(t);
            for (TypeInfo nt : t.nested) if (nt.simpleName.equals(n)) return Ref.ofRt4(nt);
        }
        String single = ctx.file.singleImports.get(n);
        if (single != null) return single.startsWith("rt4.") ? Ref.ofRt4(types.get(single.substring(4))) : null;
        if (visibleTop(n, ctx.file)) return Ref.ofRt4(topLevel.get(n));
        return null;
    }

    static Object libraryConstant(String scope, String name) {
        switch (scope + "." + name) {
            case "Integer.MAX_VALUE": return Integer.MAX_VALUE;
            case "Integer.MIN_VALUE": return Integer.MIN_VALUE;
            case "Long.MAX_VALUE": return Long.MAX_VALUE;
            case "Long.MIN_VALUE": return Long.MIN_VALUE;
            case "Short.MAX_VALUE": return (int) Short.MAX_VALUE;
            case "Short.MIN_VALUE": return (int) Short.MIN_VALUE;
            case "Byte.MAX_VALUE": return (int) Byte.MAX_VALUE;
            case "Byte.MIN_VALUE": return (int) Byte.MIN_VALUE;
            case "Character.MAX_VALUE": return Character.MAX_VALUE;
            case "Float.MAX_VALUE": return Float.MAX_VALUE;
            case "Float.MIN_VALUE": return Float.MIN_VALUE;
            case "Float.NaN": return Float.NaN;
            case "Float.POSITIVE_INFINITY": return Float.POSITIVE_INFINITY;
            case "Float.NEGATIVE_INFINITY": return Float.NEGATIVE_INFINITY;
            case "Double.MAX_VALUE": return Double.MAX_VALUE;
            case "Double.MIN_VALUE": return Double.MIN_VALUE;
            case "Double.NaN": return Double.NaN;
            case "Double.POSITIVE_INFINITY": return Double.POSITIVE_INFINITY;
            case "Double.NEGATIVE_INFINITY": return Double.NEGATIVE_INFINITY;
            case "Math.PI": return Math.PI;
            case "Math.E": return Math.E;
            default: return null;
        }
    }

    static boolean isNum(Object o) {
        return o instanceof Integer || o instanceof Long || o instanceof Float || o instanceof Double || o instanceof Character;
    }

    static Object promote(Object o) throws NotConst {
        if (o instanceof Character) return (int) (Character) o;
        if (isNum(o)) return o;
        throw new NotConst("not numeric");
    }

    static Object[] binaryPromote(Object a, Object b) throws NotConst {
        a = promote(a); b = promote(b);
        if (a instanceof Double || b instanceof Double) return new Object[]{((Number) a).doubleValue(), ((Number) b).doubleValue()};
        if (a instanceof Float || b instanceof Float) return new Object[]{((Number) a).floatValue(), ((Number) b).floatValue()};
        if (a instanceof Long || b instanceof Long) return new Object[]{((Number) a).longValue(), ((Number) b).longValue()};
        return new Object[]{((Number) a).intValue(), ((Number) b).intValue()};
    }

    static Object binary(BinaryExpr.Operator op, Object l, Object r) throws NotConst {
        if (op == BinaryExpr.Operator.PLUS && (l instanceof String || r instanceof String)) return String.valueOf(l) + r;
        if (l instanceof Boolean && r instanceof Boolean) {
            boolean a = (Boolean) l, b = (Boolean) r;
            switch (op) {
                case AND: case BINARY_AND: return a & b;
                case OR: case BINARY_OR: return a | b;
                case XOR: return a ^ b;
                case EQUALS: return a == b;
                case NOT_EQUALS: return a != b;
                default: throw new NotConst("boolean op");
            }
        }
        if (op == BinaryExpr.Operator.LEFT_SHIFT || op == BinaryExpr.Operator.SIGNED_RIGHT_SHIFT || op == BinaryExpr.Operator.UNSIGNED_RIGHT_SHIFT) {
            Object a = promote(l);
            long n = ((Number) promote(r)).longValue();
            if (a instanceof Integer) {
                int x = (Integer) a, s = (int) n;
                switch (op) {
                    case LEFT_SHIFT: return x << s;
                    case SIGNED_RIGHT_SHIFT: return x >> s;
                    default: return x >>> s;
                }
            }
            if (a instanceof Long) {
                long x = (Long) a; int s = (int) n;
                switch (op) {
                    case LEFT_SHIFT: return x << s;
                    case SIGNED_RIGHT_SHIFT: return x >> s;
                    default: return x >>> s;
                }
            }
            throw new NotConst("shift of non-integral");
        }
        Object[] p = binaryPromote(l, r);
        Object a = p[0], b = p[1];
        if (a instanceof Integer) {
            int x = (Integer) a, y = (Integer) b;
            switch (op) {
                case PLUS: return x + y;
                case MINUS: return x - y;
                case MULTIPLY: return x * y;
                case DIVIDE: if (y == 0) throw new NotConst("/0"); return x / y;
                case REMAINDER: if (y == 0) throw new NotConst("%0"); return x % y;
                case BINARY_AND: return x & y;
                case BINARY_OR: return x | y;
                case XOR: return x ^ y;
                case LESS: return x < y;
                case GREATER: return x > y;
                case LESS_EQUALS: return x <= y;
                case GREATER_EQUALS: return x >= y;
                case EQUALS: return x == y;
                case NOT_EQUALS: return x != y;
                default: break;
            }
        } else if (a instanceof Long) {
            long x = (Long) a, y = (Long) b;
            switch (op) {
                case PLUS: return x + y;
                case MINUS: return x - y;
                case MULTIPLY: return x * y;
                case DIVIDE: if (y == 0) throw new NotConst("/0"); return x / y;
                case REMAINDER: if (y == 0) throw new NotConst("%0"); return x % y;
                case BINARY_AND: return x & y;
                case BINARY_OR: return x | y;
                case XOR: return x ^ y;
                case LESS: return x < y;
                case GREATER: return x > y;
                case LESS_EQUALS: return x <= y;
                case GREATER_EQUALS: return x >= y;
                case EQUALS: return x == y;
                case NOT_EQUALS: return x != y;
                default: break;
            }
        } else if (a instanceof Float) {
            float x = (Float) a, y = (Float) b;
            switch (op) {
                case PLUS: return x + y;
                case MINUS: return x - y;
                case MULTIPLY: return x * y;
                case DIVIDE: return x / y;
                case REMAINDER: return x % y;
                case LESS: return x < y;
                case GREATER: return x > y;
                case LESS_EQUALS: return x <= y;
                case GREATER_EQUALS: return x >= y;
                case EQUALS: return x == y;
                case NOT_EQUALS: return x != y;
                default: break;
            }
        } else {
            double x = (Double) a, y = (Double) b;
            switch (op) {
                case PLUS: return x + y;
                case MINUS: return x - y;
                case MULTIPLY: return x * y;
                case DIVIDE: return x / y;
                case REMAINDER: return x % y;
                case LESS: return x < y;
                case GREATER: return x > y;
                case LESS_EQUALS: return x <= y;
                case GREATER_EQUALS: return x >= y;
                case EQUALS: return x == y;
                case NOT_EQUALS: return x != y;
                default: break;
            }
        }
        throw new NotConst("op " + op);
    }

    static Object castPrim(PrimitiveType.Primitive p, Object v) throws NotConst {
        if (p == PrimitiveType.Primitive.BOOLEAN) {
            if (v instanceof Boolean) return v;
            throw new NotConst("cast to boolean");
        }
        Object n = promote(v);
        Number num = (Number) n;
        switch (p) {
            case BYTE: return (int) (byte) toLongForCast(n);
            case SHORT: return (int) (short) toLongForCast(n);
            case CHAR: return (char) toLongForCast(n);
            case INT: return n instanceof Float ? (int) (float) (Float) n : n instanceof Double ? (int) (double) (Double) n : (int) num.longValue();
            case LONG: return n instanceof Float ? (long) (float) (Float) n : n instanceof Double ? (long) (double) (Double) n : num.longValue();
            case FLOAT: return num instanceof Long ? (float) num.longValue() : num instanceof Integer ? (float) num.intValue() : num.floatValue();
            case DOUBLE: return num instanceof Long ? (double) num.longValue() : num.doubleValue();
            default: throw new NotConst("cast");
        }
    }

    // (byte)/(short)/(char) of float/double go through int first, per JLS 5.1.3.
    static long toLongForCast(Object n) {
        if (n instanceof Float) return (int) (float) (Float) n;
        if (n instanceof Double) return (int) (double) (Double) n;
        return ((Number) n).longValue();
    }

    // Assignment conversion of a constant to the declared type.
    static Object convertTo(Type t, Object v) throws NotConst {
        if (t instanceof PrimitiveType) return castPrim(((PrimitiveType) t).getType(), v);
        if (t.asString().equals("String")) {
            if (v instanceof String) return v;
            throw new NotConst("String expected");
        }
        throw new NotConst("non-constant type");
    }

    // ======================================================================
    // C++ literals
    // ======================================================================

    static String literal(Type t, Object v) {
        if (t instanceof PrimitiveType) {
            switch (((PrimitiveType) t).getType()) {
                case BOOLEAN: return ((Boolean) v) ? "true" : "false";
                case BYTE: return "(jbyte)" + paren(((Number) promoteQ(v)).intValue());
                case SHORT: return "(jshort)" + paren(((Number) promoteQ(v)).intValue());
                case CHAR: return "(jchar)" + (int) (Character) v;
                case INT: return intLit(((Number) promoteQ(v)).intValue());
                case LONG: return longLit(((Number) promoteQ(v)).longValue());
                case FLOAT: return floatLit(((Number) v).floatValue());
                case DOUBLE: return doubleLit(((Number) v).doubleValue());
            }
        }
        if (v instanceof String) return stringLit((String) v);
        throw new IllegalStateException("literal of " + t);
    }

    // literal for an untyped context (constructor arguments): use the value's own Java type
    static String literalOf(Object v) {
        if (v instanceof Boolean) return ((Boolean) v) ? "true" : "false";
        if (v instanceof Character) return "(jchar)" + (int) (Character) v;
        if (v instanceof Integer) return intLit((Integer) v);
        if (v instanceof Long) return longLit((Long) v);
        if (v instanceof Float) return floatLit((Float) v);
        if (v instanceof Double) return doubleLit((Double) v);
        if (v instanceof String) return "jvm::String(" + stringLit((String) v) + ")";
        throw new IllegalStateException();
    }

    static Object promoteQ(Object v) { return v instanceof Character ? (int) (Character) v : v; }
    static String paren(int v) { return v < 0 ? "(" + v + ")" : Integer.toString(v); }
    static String intLit(int v) { return v == Integer.MIN_VALUE ? "JINT_MIN" : Integer.toString(v); }
    static String longLit(long v) { return v == Long.MIN_VALUE ? "JLONG_MIN" : "INT64_C(" + v + ")"; }

    static String floatLit(float f) {
        if (Float.isNaN(f)) return "std::numeric_limits<jfloat>::quiet_NaN()";
        if (Float.isInfinite(f)) return (f > 0 ? "" : "-") + "std::numeric_limits<jfloat>::infinity()";
        return Float.toString(f) + "f";
    }

    static String doubleLit(double d) {
        if (Double.isNaN(d)) return "std::numeric_limits<jdouble>::quiet_NaN()";
        if (Double.isInfinite(d)) return (d > 0 ? "" : "-") + "std::numeric_limits<jdouble>::infinity()";
        return Double.toString(d);
    }

    static String stringLit(String s) {
        StringBuilder b = new StringBuilder("\"");
        for (byte x : s.getBytes(StandardCharsets.UTF_8)) {
            int c = x & 0xFF;
            if (c == '"' || c == '\\') b.append('\\').append((char) c);
            else if (c >= 0x20 && c < 0x7F && c != '?') b.append((char) c);
            else if (c == '\n') b.append("\\n");
            else if (c == '\t') b.append("\\t");
            else b.append(String.format("\\%03o", c));
        }
        return b.append('"').toString();
    }

    // ======================================================================
    // Initializers
    // ======================================================================

    static void planInitializers(TypeInfo t) {
        for (FieldInfo f : t.fields) {
            if (f.init == null) continue;
            try {
                f.constValue = convertTo(f.type, eval(f.init, t, new HashSet<FieldInfo>()));
                f.constEvaluated = true;
                f.memberInit = literal(f.type, f.constValue);
                stat("initializers: constant");
                continue;
            } catch (NotConst ignored) {
            }
            if (f.init instanceof NullLiteralExpr) { f.memberInit = null; f.constEvaluated = true; continue; }
            String alloc = translateAlloc(f.init, f.type, t);
            if (alloc != null) {
                // allocations name other classes, so they go in the .cpp: clinit() or the constructors
                if (f.isStatic) f.clinitExpr = alloc; else f.ctorInit = alloc;
                stat("initializers: allocation");
            } else {
                f.pending = true;
                stat("initializers: pending (hand-port)");
            }
        }
    }

    // new T[c]..., {..}, new Rt4Type(const args): exact translations of allocation initializers.
    static String translateAlloc(Expression e, Type declared, TypeInfo ctx) {
        try {
            if (e instanceof ArrayInitializerExpr) {
                if (!(declared instanceof ArrayType)) return null;
                return arrayInit((ArrayInitializerExpr) e, (ArrayType) declared, ctx);
            }
            if (e instanceof ArrayCreationExpr) {
                ArrayCreationExpr ac = (ArrayCreationExpr) e;
                Type full = ac.getElementType();
                for (int i = 0; i < ac.getLevels().size(); i++) full = new ArrayType(full);
                if (ac.getInitializer().isPresent()) return arrayInit(ac.getInitializer().get(), (ArrayType) full, ctx);
                List<String> dims = new ArrayList<>();
                for (ArrayCreationLevel lv : ac.getLevels()) {
                    if (!lv.getDimension().isPresent()) break;
                    Object d = eval(lv.getDimension().get(), ctx, new HashSet<FieldInfo>());
                    Object di = castPrim(PrimitiveType.Primitive.INT, d);
                    dims.add(intLit((Integer) di));
                }
                int total = ac.getLevels().size();
                Type elem = ac.getElementType();
                for (int i = 0; i < total - dims.size(); i++) elem = new ArrayType(elem);
                String et = cppType(elem, ctx);
                String ets = et.endsWith(">") ? et + " " : et;
                switch (dims.size()) {
                    case 1: return "jvm::JArray<" + ets + ">(" + dims.get(0) + ")";
                    case 2: return "jvm::newArray2D<" + ets + ">(" + dims.get(0) + ", " + dims.get(1) + ")";
                    case 3: return "jvm::newArray3D<" + ets + ">(" + dims.get(0) + ", " + dims.get(1) + ", " + dims.get(2) + ")";
                    default: return null;
                }
            }
            if (e instanceof MethodCallExpr) return staticCall((MethodCallExpr) e, ctx);
            if (e instanceof NameExpr || e instanceof FieldAccessExpr) {
                FieldInfo f = fieldOf(e, ctx);
                if (f != null && f.isStatic && !(e instanceof NameExpr && f.owner != ctx && !isOuterOrAncestor(f.owner, ctx)))
                    return f.owner.cppName + "::" + f.cppName;
                return null;
            }
            if (e instanceof ObjectCreationExpr) {
                ObjectCreationExpr oc = (ObjectCreationExpr) e;
                if (oc.getAnonymousClassBody().isPresent() || oc.getScope().isPresent()) return null;
                Ref r = resolve(oc.getType(), ctx);
                if (r.rt4 == null || r.rt4.isAbstract) return null;
                List<String> args = initArgs(oc.getArguments(), ctx);
                if (args == null) return null;
                return "jvm::jnew<" + r.rt4.cppName + ">(" + String.join(", ", args) + ")";
            }
        } catch (NotConst ex) {
            return null;
        }
        return null;
    }

    // Arguments of a call or allocation in an initializer: constants, or nested translatable initializers.
    static List<String> initArgs(NodeList<Expression> in, TypeInfo ctx) {
        List<String> args = new ArrayList<>();
        for (Expression a : in) {
            if (a instanceof NullLiteralExpr) return null;     // overload ambiguity in C++
            try {
                args.add(literalOf(eval(a, ctx, new HashSet<FieldInfo>())));
            } catch (NotConst ex) {
                String t = translateAlloc(a, null, ctx);
                if (t == null) return null;
                args.add(t);
            }
        }
        return args;
    }

    static boolean isOuterOrAncestor(TypeInfo owner, TypeInfo ctx) {
        for (TypeInfo t = ctx; t != null; t = t.outer) if (t == owner || rt4Ancestors(t).contains(owner)) return true;
        return false;
    }

    // Type.method(args) or method(args) calling a static rt4 method.
    static String staticCall(MethodCallExpr mc, TypeInfo ctx) {
        TypeInfo owner = null;
        int argc = mc.getArguments().size();
        if (mc.getScope().isPresent()) {
            owner = typeByName(mc.getScope().get().toString(), ctx);
            if (owner == null) return null;
        } else {
            search:
            for (TypeInfo t = ctx; t != null; t = t.outer) {
                List<TypeInfo> chain = new ArrayList<>();
                chain.add(t);
                chain.addAll(rt4Ancestors(t));
                for (TypeInfo c : chain)
                    for (MethodInfo m : c.methods)
                        if (m.javaName.equals(mc.getNameAsString())) { owner = c; break search; }
            }
            if (owner == null) return null;
        }
        MethodInfo target = null;
        List<TypeInfo> chain = new ArrayList<>();
        chain.add(owner);
        chain.addAll(rt4Ancestors(owner));
        for (TypeInfo c : chain) {
            for (MethodInfo m : c.methods)
                if (m.javaName.equals(mc.getNameAsString()) && m.isStatic && m.paramTypes.size() == argc) { target = m; break; }
            if (target != null) break;
        }
        if (target == null) return null;
        List<String> args = initArgs(mc.getArguments(), ctx);
        if (args == null) return null;
        return target.owner.cppName + "::" + target.cppName + "(" + String.join(", ", args) + ")";
    }

    static String arrayInit(ArrayInitializerExpr ai, ArrayType at, TypeInfo ctx) throws NotConst {
        Type comp = at.getComponentType();
        String ct = cppType(at, ctx);
        List<String> parts = new ArrayList<>();
        for (Expression v : ai.getValues()) {
            if (v instanceof ArrayInitializerExpr) {
                if (!(comp instanceof ArrayType)) throw new NotConst("nested init");
                parts.add(arrayInit((ArrayInitializerExpr) v, (ArrayType) comp, ctx));
            } else if (v instanceof NullLiteralExpr) {
                parts.add(cppType(comp, ctx) + "()");
            } else if (comp instanceof PrimitiveType || comp.asString().equals("String")) {
                parts.add(literal(comp, convertTo(comp, eval(v, ctx, new HashSet<FieldInfo>()))));
            } else {
                String alloc = translateAlloc(v, comp, ctx);
                if (alloc == null) throw new NotConst("element");
                parts.add(alloc);
            }
        }
        StringBuilder b = new StringBuilder(ct).append('{');
        int lineLen = 0;
        for (int i = 0; i < parts.size(); i++) {
            if (i > 0) { b.append(','); lineLen++; }
            if (lineLen > 100) { b.append("\n        "); lineLen = 0; }
            else if (i > 0) { b.append(' '); }
            b.append(parts.get(i));
            lineLen += parts.get(i).length() + 1;
        }
        return b.append('}').toString();
    }

    // ======================================================================
    // Trivial bodies
    // ======================================================================

    static void planBodies(TypeInfo t) {
        boolean pendingInstance = false;
        for (FieldInfo f : t.fields) if (!f.isStatic && f.pending) pendingInstance = true;
        boolean instanceBlocks = false;
        for (BodyDeclaration<?> m : t.decl.getMembers())
            if (m instanceof InitializerDeclaration && !((InitializerDeclaration) m).isStatic()) instanceBlocks = true;

        for (MethodInfo m : t.methods) {
            if (m.isAbstract || m.isNative || !m.decl.getBody().isPresent()) continue;
            if (!m.isSync) m.autoBody = trivialMethodBody(m, t);
            if (m.autoBody == null && translating(t)) translateMethod(m, t);
            stat(m.autoBody != null ? "methods: translated" : "methods: stub");
        }
        for (CtorInfo c : t.ctors) {
            if (!pendingInstance && !instanceBlocks) trivialCtor(c, t);
            if (c.autoBody == null && translating(t)) {
                translateCtor(c, t);
                if (c.txBody != null) c.autoBody = "";
            }
            stat(c.autoBody != null ? "constructors: translated" : "constructors: stub");
        }
        if (t.ctors.isEmpty() && !t.isInterface) {
            CtorInfo c = new CtorInfo();
            c.owner = t;
            if (!pendingInstance && !instanceBlocks) c.autoBody = "";
            else if (translating(t)) {
                translateCtor(c, t);
                if (c.txBody != null) c.autoBody = "";
            }
            t.ctors.add(c);
        }
    }

    static String trivialMethodBody(MethodInfo m, TypeInfo t) {
        NodeList<Statement> st = m.decl.getBody().get().getStatements();
        Set<String> params = new HashSet<>(m.javaParamNames);
        if (st.isEmpty()) return m.returnType.equals("void") ? "" : null;
        if (st.size() != 1) return null;
        Statement s = st.get(0);
        if (s instanceof ReturnStmt && ((ReturnStmt) s).getExpression().isPresent()) {
            Expression e = ((ReturnStmt) s).getExpression().get();
            Type rt = m.decl.getType();
            if (rt instanceof PrimitiveType || rt.asString().equals("String")) {
                try {
                    return "return " + literal(rt, convertTo(rt, eval(e, t, new HashSet<FieldInfo>()))) + ";";
                } catch (NotConst ignored) {
                }
            }
            if (e instanceof NullLiteralExpr && !(rt instanceof PrimitiveType)) return "return " + m.returnType + "();";
            String fe = fieldRef(e, t, params, m.isStatic);
            if (fe != null) {
                FieldInfo f = fieldOf(e, t);
                if (f != null && sameType(f.type, rt, t)) return "return " + fe + ";";
            }
            if (e instanceof NameExpr && params.contains(((NameExpr) e).getNameAsString()))
                return "return " + m.paramNames.get(m.javaParamNames.indexOf(((NameExpr) e).getNameAsString())) + ";";
            return null;
        }
        if (s instanceof ExpressionStmt && m.returnType.equals("void")) {
            String a = simpleAssign(((ExpressionStmt) s).getExpression(), t, m.javaParamNames, m.paramNames, m.isStatic);
            return a;
        }
        return null;
    }

    static boolean sameType(Type a, Type b, TypeInfo ctx) { return cppType(a, ctx).equals(cppType(b, ctx)); }

    // `this.f` / `f` (a field of this class or an ancestor, not shadowed by a parameter) -> C++ access
    static String fieldRef(Expression e, TypeInfo t, Set<String> params, boolean inStatic) {
        FieldInfo f = fieldOf(e, t);
        if (f == null) return null;
        if (e instanceof NameExpr && params.contains(((NameExpr) e).getNameAsString())) return null;
        if (!f.isStatic && inStatic) return null;
        if (f.isStatic) return f.owner.cppName + "::" + f.cppName;
        return "this->" + f.cppName;
    }

    static FieldInfo fieldOf(Expression e, TypeInfo t) {
        if (e instanceof NameExpr) return lookupField(((NameExpr) e).getNameAsString(), t);
        if (e instanceof FieldAccessExpr) {
            FieldAccessExpr fa = (FieldAccessExpr) e;
            if (fa.getScope() instanceof ThisExpr) return lookupFieldIn(fa.getNameAsString(), t);
            TypeInfo owner = typeByName(fa.getScope().toString(), t);
            if (owner != null) {
                FieldInfo f = lookupFieldIn(fa.getNameAsString(), owner);
                if (f != null && f.isStatic) return f;
            }
        }
        return null;
    }

    // `this.f = p;`, `f = p;`, `this.f = <const>;`
    static String simpleAssign(Expression e, TypeInfo t, List<String> javaParams, List<String> cppParams, boolean inStatic) {
        if (!(e instanceof AssignExpr)) return null;
        AssignExpr a = (AssignExpr) e;
        if (a.getOperator() != AssignExpr.Operator.ASSIGN) return null;
        Set<String> params = new HashSet<>(javaParams);
        String target = fieldRef(a.getTarget(), t, params, inStatic);
        FieldInfo f = fieldOf(a.getTarget(), t);
        if (target == null || f == null || f.isVolatile && !(f.type instanceof PrimitiveType)) return null;
        Expression v = a.getValue();
        if (v instanceof NameExpr && params.contains(((NameExpr) v).getNameAsString())) {
            int i = javaParams.indexOf(((NameExpr) v).getNameAsString());
            Parameter p = paramDecl(a, ((NameExpr) v).getNameAsString());
            if (p == null || !sameType(p.getType(), f.type, t) || p.isVarArgs()) return null;
            return target + " = " + cppParams.get(i) + ";";
        }
        if (f.type instanceof PrimitiveType || f.type.asString().equals("String")) {
            try {
                return target + " = " + literal(f.type, convertTo(f.type, eval(v, t, new HashSet<FieldInfo>()))) + ";";
            } catch (NotConst ignored) {
            }
        }
        if (v instanceof NullLiteralExpr && !(f.type instanceof PrimitiveType)) return target + " = nullptr;";
        return null;
    }

    static Parameter paramDecl(Node inside, String name) {
        Optional<Node> n = Optional.of(inside);
        while (n.isPresent()) {
            Node x = n.get();
            if (x instanceof CallableDeclaration) {
                for (Object o : ((CallableDeclaration<?>) x).getParameters()) {
                    Parameter p = (Parameter) o;
                    if (p.getNameAsString().equals(name)) return p;
                }
                return null;
            }
            n = x.getParentNode();
        }
        return null;
    }

    static void trivialCtor(CtorInfo c, TypeInfo t) {
        NodeList<Statement> st = c.decl.getBody().getStatements();
        List<String> body = new ArrayList<>();
        String init = null;
        for (int i = 0; i < st.size(); i++) {
            Statement s = st.get(i);
            if (i == 0 && s instanceof ExplicitConstructorInvocationStmt) {
                ExplicitConstructorInvocationStmt ec = (ExplicitConstructorInvocationStmt) s;
                if (ec.isThis() || ec.getExpression().isPresent() || t.superType() == null) return;
                List<String> args = new ArrayList<>();
                for (Expression a : ec.getArguments()) {
                    if (a instanceof NameExpr && c.javaParamNames.contains(((NameExpr) a).getNameAsString()))
                        args.add(c.paramNames.get(c.javaParamNames.indexOf(((NameExpr) a).getNameAsString())));
                    else {
                        try {
                            args.add(literalOf(eval(a, t, new HashSet<FieldInfo>())));
                        } catch (NotConst ex) {
                            return;
                        }
                    }
                }
                init = t.superType().cppName.substring(t.superType().cppName.lastIndexOf(':') + 1) + "(" + String.join(", ", args) + ")";
                continue;
            }
            if (!(s instanceof ExpressionStmt)) return;
            String a = simpleAssign(((ExpressionStmt) s).getExpression(), t, c.javaParamNames, c.paramNames, false);
            if (a == null) return;
            body.add(a);
        }
        c.autoInit = init;
        c.autoBody = String.join("\n    ", body);
    }

    // Base classes whose subclasses' stub constructors need a no-op constructor.
    static void planUninit() {
        boolean changed = true;
        while (changed) {
            changed = false;
            for (TypeInfo t : types.values()) {
                if (t.isInterface) continue;
                TypeInfo b = t.superType();
                if (b == null || b.needsUninit || hasCppDefaultCtor(b)) continue;
                boolean need = t.needsUninit;
                for (CtorInfo c : t.ctors) if (c.autoBody == null) need = true;  // stubs cannot run the real super(...)
                if (need) { b.needsUninit = true; changed = true; }
            }
        }
        for (TypeInfo t : types.values()) if (t.needsUninit) stat("classes given an Uninit constructor");
    }

    static boolean hasCppDefaultCtor(TypeInfo t) {
        for (CtorInfo c : t.ctors) if (c.paramTypes.isEmpty()) return true;
        return t.ctors.isEmpty();
    }

    // ======================================================================
    // Body translation (--translate=A,B,... or --translate-all)
    //
    // Translates whole method and constructor bodies of the selected classes. A body that
    // uses anything this translator does not handle exactly stays a stub (with the reason in
    // the report), so the output always compiles and only the leftovers need hand-porting.
    // ======================================================================

    static final Set<String> translateClasses = new HashSet<>();
    static boolean translateAll;
    static final List<String> untranslated = new ArrayList<>();
    static final String TRANSLATED_MARK = "Translated by tools/java2cpp";

    static boolean translating(TypeInfo t) {
        TypeInfo top = t;
        while (top.outer != null) top = top.outer;
        return translateAll || translateClasses.contains(top.simpleName);
    }

    static TypeInfo topOf(TypeInfo t) {
        while (t.outer != null) t = t.outer;
        return t;
    }

    static final Map<TypeInfo, Set<String>> extraIncludes = new HashMap<>();

    static final class Untranslatable extends RuntimeException {
        Untranslatable(String m) { super(m, null, false, false); }
    }

    static Untranslatable fail(String why, Node n) { return new Untranslatable(why + " (line " + line(n) + ")"); }

    // ---- types of expressions ------------------------------------------------

    static final class JT {
        static final int PRIM = 0, ARRAY = 1, CLASS = 2, NULL = 3, VOID = 4;
        final int kind;
        final String prim;
        final JT elem;
        final Ref ref;

        JT(int kind, String prim, JT elem, Ref ref) { this.kind = kind; this.prim = prim; this.elem = elem; this.ref = ref; }

        static JT prim(String p) { return new JT(PRIM, p, null, null); }
        static JT array(JT e) { return new JT(ARRAY, null, e, null); }
        static JT cls(Ref r) { return new JT(CLASS, null, null, r); }
        static final JT NUL = new JT(NULL, null, null, null), VOID_T = new JT(VOID, null, null, null);
        static final JT INT = prim("int"), LONG = prim("long"), BOOL = prim("boolean"), DOUBLE = prim("double"),
                FLOAT = prim("float"), CHAR = prim("char");
        static JT string() { Ref r = new Ref(); r.string = true; return cls(r); }
        static JT object() { Ref r = new Ref(); r.object = true; return cls(r); }

        boolean isPrim() { return kind == PRIM; }
        boolean is(String p) { return kind == PRIM && prim.equals(p); }
        boolean isBool() { return is("boolean"); }
        boolean isNumeric() { return kind == PRIM && !prim.equals("boolean"); }
        boolean isIntegral() { return isNumeric() && !prim.equals("float") && !prim.equals("double"); }
        boolean isFloating() { return is("float") || is("double"); }
        boolean isString() { return kind == CLASS && ref.string; }
        boolean isObject() { return kind == CLASS && ref.object; }
        boolean isRefLike() { return kind == ARRAY || kind == CLASS || kind == NULL; }
        TypeInfo rt4() { return kind == CLASS ? ref.rt4 : null; }
        String ext() { return kind == CLASS ? ref.ext : null; }
    }

    static JT jt(Type ty, TypeInfo ctx) {
        if (ty instanceof PrimitiveType) return JT.prim(((PrimitiveType) ty).getType().asString());
        if (ty instanceof ArrayType) return JT.array(jt(((ArrayType) ty).getComponentType(), ctx));
        if (ty instanceof VoidType) return JT.VOID_T;
        if (ty instanceof ClassOrInterfaceType) return JT.cls(resolve((ClassOrInterfaceType) ty, ctx));
        throw new Untranslatable("type " + ty);
    }

    static String cpp(JT j, TypeInfo ctx) {
        switch (j.kind) {
            case JT.PRIM: return "j" + j.prim;
            case JT.ARRAY: { String c = cpp(j.elem, ctx); return "jvm::JArray<" + c + (c.endsWith(">") ? " >" : ">"); }
            case JT.CLASS: return cppRef(j.ref, ctx);
            case JT.VOID: return "void";
        }
        throw new Untranslatable("no C++ type for null");
    }

    static boolean sameJT(JT a, JT b, TypeInfo ctx) {
        if (a.kind == JT.NULL || b.kind == JT.NULL) return a.kind == b.kind;
        return cpp(a, ctx).equals(cpp(b, ctx));
    }

    static final List<String> WIDEN = Arrays.asList("byte", "short", "int", "long", "float", "double");

    static boolean widens(String from, String to) {
        if (from.equals(to)) return true;
        if (from.equals("boolean") || to.equals("boolean")) return false;
        if (from.equals("char")) return WIDEN.indexOf(to) >= WIDEN.indexOf("int");
        if (to.equals("char")) return false;
        return WIDEN.indexOf(from) <= WIDEN.indexOf(to);
    }

    static boolean isSubclass(TypeInfo sub, TypeInfo sup) {
        return sub == sup || rt4Ancestors(sub).contains(sup);
    }

    // Java method-invocation compatibility score: -1 incompatible, higher is more specific.
    static int score(JT from, JT to, TypeInfo ctx) {
        if (from.kind == JT.PRIM && to.kind == JT.PRIM) return from.prim.equals(to.prim) ? 4 : widens(from.prim, to.prim) ? 2 : -1;
        if (from.kind == JT.PRIM || to.kind == JT.PRIM) return -1;
        if (from.kind == JT.NULL) return 1;
        if (to.isObject()) return from.isObject() ? 4 : 1;
        if (from.kind == JT.ARRAY && to.kind == JT.ARRAY) return sameJT(from, to, ctx) ? 4 : covariantObjectArray(from, to) ? 1 : -1;
        if (from.kind == JT.ARRAY || to.kind == JT.ARRAY) return -1;
        if (from.isString() || to.isString()) return from.isString() && to.isString() ? 4 : -1;
        if (from.rt4() != null && to.rt4() != null) return from.rt4() == to.rt4() ? 4 : isSubclass(from.rt4(), to.rt4()) ? 3 : -1;
        if (from.ext() != null && to.ext() != null) return from.ext().equals(to.ext()) ? 4 : 1;   // JDK hierarchy unknown
        if (from.rt4() != null && to.ext() != null) return isSubclassOfExt(from.rt4(), to.ext()) ? 3 : -1;
        return -1;
    }

    static boolean isSubclassOfExt(TypeInfo t, String ext) {
        for (TypeInfo c = t; c != null; c = c.superType()) {
            if (c.superRef != null && ext.equals(c.superRef.ext)) return true;
            for (Ref r : c.interfaces) if (ext.equals(r.ext)) return true;
        }
        return false;
    }

    static JT binaryPromote(JT a, JT b) {
        if (a.is("double") || b.is("double")) return JT.DOUBLE;
        if (a.is("float") || b.is("float")) return JT.FLOAT;
        if (a.is("long") || b.is("long")) return JT.LONG;
        return JT.INT;
    }

    static JT unaryPromote(JT a) {
        if (a.is("byte") || a.is("short") || a.is("char")) return JT.INT;
        return a;
    }

    // ---- translation context -------------------------------------------------

    static final class Local {
        final String cpp;
        final JT type;
        Local(String cpp, JT type) { this.cpp = cpp; this.type = type; }
    }

    static final class Tx {
        final TypeInfo t;
        final boolean isStatic, isCtor;
        final Deque<Map<String, Local>> scopes = new ArrayDeque<>();
        final Map<String, Integer> cppNamesUsed = new HashMap<>();
        final Deque<String[]> labels = new ArrayDeque<>();   // {java label, break target, continue target}
        final Set<String> catchParams = new HashSet<>();
        JT returnType;
        boolean thisAsValue;
        int labelSeq, seqN;

        Tx(TypeInfo t, boolean isStatic, boolean isCtor) { this.t = t; this.isStatic = isStatic; this.isCtor = isCtor; push(); }

        void push() { scopes.push(new HashMap<String, Local>()); }
        void pop() { scopes.pop(); }

        Local local(String n) {
            for (Map<String, Local> m : scopes) if (m.containsKey(n)) return m.get(n);
            return null;
        }

        Local declare(String javaName, JT type) {
            String cpp = safeName(javaName);
            // C++ forbids redeclaring a name in a nested scope of the same function only for
            // parameters vs. outermost block; Java forbids shadowing locals entirely, so a plain
            // name is safe unless an outer class field is reached through the bare name later.
            Local l = new Local(cpp, type);
            scopes.peek().put(javaName, l);
            return l;
        }

        void include(TypeInfo ti) { if (topOf(ti) != topOf(t)) extraIncludes.computeIfAbsent(topOf(t), k -> new TreeSet<String>()).add("rt4/" + ti.fileBase + ".h"); }
        // a value of type j is copied around: Ref<T> needs T complete
        JT need(JT j) {
            JT e = j;
            while (e != null && e.kind == JT.ARRAY) e = e.elem;
            if (e != null && e.rt4() != null) include(e.rt4());
            return j;
        }

        void sysInclude(String h) { extraIncludes.computeIfAbsent(topOf(t), k -> new TreeSet<String>()).add(h); }
    }

    // An expression translated to C++, with its Java type. For a name that denotes a type
    // (scope of a static access), typeRef or extType is set and code is the C++ type name.
    static final class E {
        final String c;
        final JT t;
        TypeInfo typeRef;
        String extType;
        boolean isThis;     // `this` (raw pointer in C++)
        E(String c, JT t) { this.c = c; this.t = t; }
    }

    static E typeE(TypeInfo ti) { E e = new E(ti.cppName, null); e.typeRef = ti; return e; }
    static E extE(String fq) { E e = new E(fq, null); e.extType = fq; return e; }

    // ---- entry points ----------------------------------------------------------

    static void translateMethod(MethodInfo m, TypeInfo t) {
        Tx x = new Tx(t, m.isStatic, false);
        try {
            for (Parameter p : m.decl.getParameters()) {
                if (p.isVarArgs()) throw fail("varargs", p);
                x.scopes.peek().put(p.getNameAsString(), new Local(safeName(p.getNameAsString()), jt(p.getType(), t)));
            }
            x.returnType = jt(m.decl.getType(), t);
            // covariant override: C++ declares the base type; Ref<Derived> converts implicitly
            StringBuilder b = new StringBuilder();
            if (m.isSync) b.append("    JSYNCHRONIZED(").append(m.isStatic ? "classMonitor" : "monitor").append(");\n");
            blockBody(m.decl.getBody().get(), x, b, "    ");
            m.txBody = b.toString();
            stat("methods: translated (body)");
        } catch (Untranslatable u) {
            untranslated.add(t.javaName + "." + m.javaName + ": " + u.getMessage());
            stat("methods: untranslatable");
        }
    }

    static void translateCtor(CtorInfo c, TypeInfo t) {
        Tx x = new Tx(t, false, true);
        try {
            for (BodyDeclaration<?> m : t.decl.getMembers())
                if (m instanceof InitializerDeclaration && !((InitializerDeclaration) m).isStatic()) throw new Untranslatable("instance initializer block");
            if (c.decl != null)
                for (Parameter p : c.decl.getParameters()) {
                    if (p.isVarArgs()) throw fail("varargs", p);
                    x.scopes.peek().put(p.getNameAsString(), new Local(safeName(p.getNameAsString()), jt(p.getType(), t)));
                }
            x.returnType = JT.VOID_T;
            NodeList<Statement> st = c.decl != null ? c.decl.getBody().getStatements() : new NodeList<Statement>();
            String init = null;
            int start = 0;
            if (!st.isEmpty() && st.get(0) instanceof ExplicitConstructorInvocationStmt) {
                ExplicitConstructorInvocationStmt ec = (ExplicitConstructorInvocationStmt) st.get(0);
                if (ec.getExpression().isPresent()) throw fail("qualified super()", ec);
                TypeInfo target = ec.isThis() ? t : t.superType();
                if (target == null) {
                    if (!ec.isThis() && t.superRef != null) throw fail("super(...) of a JDK class", ec);
                } else {
                    if (new Seq(x, ec.getArguments()).any()) throw fail("argument order in super(...)", ec);
                    List<E> args = args(ec.getArguments(), x);
                    CtorInfo tc = pickCtor(target, args, ec);
                    init = target.simpleName + "(" + joinArgs(args, tc.paramTypes, ctorParamJTs(tc), target.ctors.size() > 1, x) + ")";
                }
                start = 1;
            }
            StringBuilder b = new StringBuilder();
            boolean delegating = start == 1 && ((ExplicitConstructorInvocationStmt) st.get(0)).isThis();
            // Every instance field initializer runs here, after super(), in declaration order, as in Java:
            // allocation (ctorInit) and translated (pending) ones interleave, and either kind can read the
            // stream (VorbisResidue's readBits calls), so emitCtor must not hoist the ctorInit ones.
            if (!delegating)
                for (FieldInfo f : t.fields) {
                    if (f.isStatic) continue;
                    if (f.pending)
                        b.append("    this->").append(f.cppName).append(" = ").append(exprTo(f.init, jt(f.type, t), x)).append(";  // field initializer\n");
                    else if (f.ctorInit != null)
                        b.append("    this->").append(f.cppName).append(" = ").append(f.ctorInit).append(";  // field initializer\n");
                }
            for (int i = start; i < st.size(); i++) stmt(st.get(i), x, b, "    ");
            String body = b.toString();
            if (x.thisAsValue) body = "    jvm::CtorGuard ctorGuard_(this);  // `this` escapes during construction\n" + body;
            c.autoInit = init;
            c.txBody = body;
            stat("constructors: translated (body)");
        } catch (Untranslatable u) {
            untranslated.add(t.javaName + ".<init>: " + u.getMessage());
            stat("constructors: untranslatable");
        }
    }

    static List<JT> ctorParamJTs(CtorInfo c) {
        List<JT> r = new ArrayList<>();
        if (c.decl != null) for (Parameter p : c.decl.getParameters()) r.add(jt(p.getType(), c.owner));
        return r;
    }

    static List<JT> methodParamJTs(MethodInfo m) {
        List<JT> r = new ArrayList<>();
        for (Parameter p : m.decl.getParameters()) r.add(jt(p.getType(), m.owner));
        return r;
    }

    // ---- statements ------------------------------------------------------------

    static void blockBody(BlockStmt blk, Tx x, StringBuilder b, String ind) {
        x.push();
        for (Statement s : blk.getStatements()) stmt(s, x, b, ind);
        x.pop();
    }

    // a statement used as the body of if/loop: always braced
    static void braced(Statement s, Tx x, StringBuilder b, String ind) {
        b.append(" {\n");
        if (s instanceof BlockStmt) blockBody((BlockStmt) s, x, b, ind + "    ");
        else { x.push(); stmt(s, x, b, ind + "    "); x.pop(); }
        b.append(ind).append("}");
    }

    static void stmt(Statement s, Tx x, StringBuilder b, String ind) {
        if (s instanceof BlockStmt) {
            b.append(ind).append("{\n");
            blockBody((BlockStmt) s, x, b, ind + "    ");
            b.append(ind).append("}\n");
        } else if (s instanceof ExpressionStmt) {
            Expression e = ((ExpressionStmt) s).getExpression();
            if (e instanceof VariableDeclarationExpr) {
                varDecl((VariableDeclarationExpr) e, x, b, ind);
            } else {
                b.append(ind).append(exprStmt(e, x)).append(";\n");
            }
        } else if (s instanceof IfStmt) {
            IfStmt is = (IfStmt) s;
            b.append(ind);
            while (true) {
                b.append("if (").append(cond(is.getCondition(), x)).append(")");
                braced(is.getThenStmt(), x, b, ind);
                if (!is.getElseStmt().isPresent()) break;
                Statement el = is.getElseStmt().get();
                if (el instanceof IfStmt) { b.append(" else "); is = (IfStmt) el; continue; }
                b.append(" else");
                braced(el, x, b, ind);
                break;
            }
            b.append('\n');
        } else if (s instanceof WhileStmt) {
            WhileStmt w = (WhileStmt) s;
            loop(null, "while (" + cond(w.getCondition(), x) + ")", w.getBody(), null, x, b, ind);
        } else if (s instanceof DoStmt) {
            DoStmt d = (DoStmt) s;
            loop(null, "do", d.getBody(), d.getCondition(), x, b, ind);
        } else if (s instanceof ForStmt) {
            forStmt(null, (ForStmt) s, x, b, ind);
        } else if (s instanceof ForEachStmt) {
            forEach(null, (ForEachStmt) s, x, b, ind);
        } else if (s instanceof LabeledStmt) {
            labeled((LabeledStmt) s, x, b, ind);
        } else if (s instanceof ReturnStmt) {
            ReturnStmt r = (ReturnStmt) s;
            if (!r.getExpression().isPresent()) { b.append(ind).append("return;\n"); return; }
            if (x.isCtor) throw fail("return value in constructor", s);
            Expression re = r.getExpression().get();
            b.append(ind).append("return ").append(exprTo(re, x.returnType, x)).append(";\n");
        } else if (s instanceof BreakStmt) {
            BreakStmt bs = (BreakStmt) s;
            if (!bs.getLabel().isPresent()) { b.append(ind).append("break;\n"); return; }
            b.append(ind).append("goto ").append(labelTarget(bs.getLabel().get().asString(), 1, x, s)).append(";\n");
        } else if (s instanceof ContinueStmt) {
            ContinueStmt cs = (ContinueStmt) s;
            if (!cs.getLabel().isPresent()) { b.append(ind).append("continue;\n"); return; }
            b.append(ind).append("goto ").append(labelTarget(cs.getLabel().get().asString(), 2, x, s)).append(";\n");
        } else if (s instanceof ThrowStmt) {
            b.append(ind).append(throwStmt((ThrowStmt) s, x)).append(";\n");
        } else if (s instanceof TryStmt) {
            tryStmt((TryStmt) s, x, b, ind);
        } else if (s instanceof SwitchStmt) {
            switchStmt((SwitchStmt) s, x, b, ind);
        } else if (s instanceof SynchronizedStmt) {
            SynchronizedStmt ss = (SynchronizedStmt) s;
            b.append(ind).append("{\n").append(ind).append("    JSYNCHRONIZED(").append(monitorOf(ss.getExpression(), x)).append(");\n");
            blockBody(ss.getBody(), x, b, ind + "    ");
            b.append(ind).append("}\n");
        } else if (s instanceof EmptyStmt) {
            b.append(ind).append(";\n");
        } else if (s instanceof ExplicitConstructorInvocationStmt) {
            throw fail("constructor call not first", s);
        } else {
            throw fail("statement " + s.getClass().getSimpleName(), s);
        }
    }

    static MethodInfo enclosingMethod(Node n, Tx x) {
        Optional<MethodDeclaration> md = n.findAncestor(MethodDeclaration.class);
        if (!md.isPresent()) return null;
        for (MethodInfo m : x.t.methods) if (m.decl == md.get()) return m;
        return null;
    }

    static String monitorOf(Expression e, Tx x) {
        if (e instanceof ThisExpr && !((ThisExpr) e).getTypeName().isPresent()) {
            if (x.isStatic) throw fail("this in static", e);
            return x.t.hasSyncInstance ? "this->monitor" : "this->javaMonitor()";
        }
        if (e instanceof ClassExpr) {
            Type ty = ((ClassExpr) e).getType();
            JT j = jt(ty, x.t);
            if (j.rt4() == null || !j.rt4().hasSyncStatic) throw fail("synchronized(X.class) without a classMonitor", e);
            x.include(j.rt4());
            return j.rt4().cppName + "::classMonitor";
        }
        E o = expr(e, x);
        if (o.t.rt4() != null && o.t.rt4().hasSyncInstance) return o.c + "->monitor";
        if (o.t.kind == JT.ARRAY || o.t.isString()) throw fail("synchronized on an array or String", e);
        if (o.isThis) return "this->javaMonitor()";
        return "jvm::monitorOf(" + o.c + ")";
    }

    static void varDecl(VariableDeclarationExpr vd, Tx x, StringBuilder b, String ind) {
        for (VariableDeclarator v : vd.getVariables()) {
            JT ty = x.need(jt(v.getType(), x.t));
            String init;
            if (v.getInitializer().isPresent()) init = exprTo(v.getInitializer().get(), ty, x);
            else init = ty.isPrim() ? zeroOf(ty) : null;
            Local l = x.declare(v.getNameAsString(), ty);
            b.append(ind).append(cpp(ty, x.t)).append(' ').append(l.cpp);
            if (init != null) b.append(" = ").append(init);
            b.append(";\n");
        }
    }

    static String zeroOf(JT t) {
        if (t.isBool()) return "false";
        return "0";
    }

    // Loops. label: {java label, break target, continue target} when labelled.
    static void loop(String[] label, String head, Statement body, Expression doCond, Tx x, StringBuilder b, String ind) {
        b.append(ind).append(head);
        if (label != null && label[2] != null) {
            b.append(" {\n").append(ind).append("    {\n");
            x.push();
            if (body instanceof BlockStmt) blockBody((BlockStmt) body, x, b, ind + "        ");
            else stmt(body, x, b, ind + "        ");
            x.pop();
            b.append(ind).append("    }\n").append(ind).append("    ").append(label[2]).append(":;\n").append(ind).append("}");
        } else {
            braced(body, x, b, ind);
        }
        if (doCond != null) b.append(" while (").append(cond(doCond, x)).append(");");
        b.append('\n');
        if (label != null && label[1] != null) b.append(ind).append(label[1]).append(":;\n");
    }

    static void forStmt(String[] label, ForStmt f, Tx x, StringBuilder b, String ind) {
        x.push();
        StringBuilder init = new StringBuilder();
        boolean wrapped = false;
        NodeList<Expression> in = f.getInitialization();
        if (in.size() == 1 && in.get(0) instanceof VariableDeclarationExpr) {
            VariableDeclarationExpr vd = (VariableDeclarationExpr) in.get(0);
            List<String> parts = new ArrayList<>();
            String ty = null;
            for (VariableDeclarator v : vd.getVariables()) {
                JT j = jt(v.getType(), x.t);
                String c = cpp(j, x.t);
                if (ty != null && !ty.equals(c)) throw fail("for-init declares different types", f);
                ty = c;
                String iv = v.getInitializer().isPresent() ? exprTo(v.getInitializer().get(), j, x) : zeroOf(j);
                Local l = x.declare(v.getNameAsString(), j);
                parts.add((parts.isEmpty() ? "" : "") + l.cpp + " = " + iv);
            }
            init.append(ty).append(' ').append(String.join(", ", parts));
        } else {
            List<String> parts = new ArrayList<>();
            for (Expression e : in) {
                if (e instanceof VariableDeclarationExpr) throw fail("mixed for-init", f);
                parts.add(exprStmt(e, x));
            }
            init.append(String.join(", ", parts));
        }
        String c = f.getCompare().isPresent() ? cond(f.getCompare().get(), x) : "";
        List<String> upd = new ArrayList<>();
        for (Expression e : f.getUpdate()) upd.add(exprStmt(e, x));
        loop(label, "for (" + init + "; " + c + "; " + String.join(", ", upd) + ")", f.getBody(), null, x, b, ind);
        x.pop();
    }

    static void forEach(String[] label, ForEachStmt f, Tx x, StringBuilder b, String ind) {
        E it = expr(f.getIterable(), x);
        if (it.t.kind != JT.ARRAY) throw fail("for-each over a non-array", f);
        x.push();
        VariableDeclarator v = f.getVariable().getVariables().get(0);
        JT j = jt(v.getType(), x.t);
        Local l = x.declare(v.getNameAsString(), j);
        loop(label, "for (" + cpp(j, x.t) + " " + l.cpp + " : " + it.c + ")", f.getBody(), null, x, b, ind);
        x.pop();
    }

    static void labeled(LabeledStmt ls, Tx x, StringBuilder b, String ind) {
        String name = ls.getLabel().asString();
        Statement s = ls.getStatement();
        boolean brk = false, cont = false;
        for (BreakStmt bs : s.findAll(BreakStmt.class)) if (bs.getLabel().isPresent() && bs.getLabel().get().asString().equals(name)) brk = true;
        for (ContinueStmt cs : s.findAll(ContinueStmt.class)) if (cs.getLabel().isPresent() && cs.getLabel().get().asString().equals(name)) cont = true;
        int n = ++x.labelSeq;
        String[] label = {name, brk ? name + "_break" + n : null, cont ? name + "_continue" + n : null};
        x.labels.push(label);
        try {
            if (s instanceof ForStmt) forStmt(label, (ForStmt) s, x, b, ind);
            else if (s instanceof ForEachStmt) forEach(label, (ForEachStmt) s, x, b, ind);
            else if (s instanceof WhileStmt) loop(label, "while (" + cond(((WhileStmt) s).getCondition(), x) + ")", ((WhileStmt) s).getBody(), null, x, b, ind);
            else if (s instanceof DoStmt) loop(label, "do", ((DoStmt) s).getBody(), ((DoStmt) s).getCondition(), x, b, ind);
            else {
                if (cont) throw fail("continue to a non-loop label", ls);
                stmt(s, x, b, ind);
                if (brk) b.append(ind).append(label[1]).append(":;\n");
            }
        } finally {
            x.labels.pop();
        }
    }

    static String labelTarget(String name, int which, Tx x, Node n) {
        for (String[] l : x.labels) if (l[0].equals(name)) {
            if (l[which] == null) throw fail("label target", n);
            return l[which];
        }
        throw fail("unknown label " + name, n);
    }

    static final Set<String> JVM_EXCEPTIONS = new HashSet<>(Arrays.asList(
            "Throwable", "Exception", "Error", "OutOfMemoryError", "RuntimeException", "NullPointerException",
            "IndexOutOfBoundsException", "ArrayIndexOutOfBoundsException", "NegativeArraySizeException",
            "ArithmeticException", "IllegalArgumentException", "NumberFormatException", "IllegalStateException",
            "ClassCastException", "IOException", "EOFException", "InterruptedException", "DataFormatException"));

    static String exceptionCpp(Type ty, Tx x, Node n) {
        if (!(ty instanceof ClassOrInterfaceType)) throw fail("exception type " + ty, n);
        Ref r = resolve((ClassOrInterfaceType) ty, x.t);
        if (r.ext == null) throw fail("rt4 exception type " + ty, n);
        String simple = r.ext.substring(r.ext.lastIndexOf('.') + 1);
        if (!JVM_EXCEPTIONS.contains(simple)) throw fail("exception type " + r.ext, n);
        return "jvm::" + simple;
    }

    static String throwStmt(ThrowStmt t, Tx x) {
        Expression e = t.getExpression();
        if (e instanceof ObjectCreationExpr) {
            ObjectCreationExpr oc = (ObjectCreationExpr) e;
            String ex = exceptionCpp(oc.getType(), x, t);
            if (oc.getArguments().isEmpty()) return "throw " + ex + "()";
            if (oc.getArguments().size() == 1) {
                E a = expr(oc.getArguments().get(0), x);
                if (a.t.isString()) return "throw " + ex + "(" + a.c + ")";
            }
            throw fail("exception constructor arguments", t);
        }
        if (e instanceof NameExpr && x.catchParams.contains(((NameExpr) e).getNameAsString())
                && x.local(((NameExpr) e).getNameAsString()) != null) {
            // rethrowing the caught exception; only exact when it is the innermost handler's
            Optional<CatchClause> cc = t.findAncestor(CatchClause.class);
            if (cc.isPresent() && cc.get().getParameter().getNameAsString().equals(((NameExpr) e).getNameAsString())) return "throw";
        }
        throw fail("throw of an expression", t);
    }

    static void tryStmt(TryStmt ts, Tx x, StringBuilder b, String ind) {
        if (!ts.getResources().isEmpty()) throw fail("try-with-resources", ts);
        if (ts.getFinallyBlock().isPresent()) throw fail("finally", ts);
        b.append(ind).append("try {\n");
        blockBody(ts.getTryBlock(), x, b, ind + "    ");
        b.append(ind).append("}");
        for (CatchClause cc : ts.getCatchClauses()) {
            Parameter p = cc.getParameter();
            List<Type> alts = new ArrayList<>();
            if (p.getType() instanceof UnionType) alts.addAll(((UnionType) p.getType()).getElements());
            else alts.add(p.getType());
            String pn = p.getNameAsString();
            boolean used = false;
            for (NameExpr ne : cc.getBody().findAll(NameExpr.class)) if (ne.getNameAsString().equals(pn)) used = true;
            for (Type alt : alts) {
                String ex = exceptionCpp(alt, x, cc);
                x.push();
                String cppName = safeName(pn);
                if (used) {
                    Ref r = new Ref();
                    r.ext = "jvm.exception";
                    x.scopes.peek().put(pn, new Local(cppName, JT.cls(r)));
                    x.catchParams.add(pn);
                }
                b.append(" catch (const ").append(ex).append("&").append(used ? " " + cppName : "").append(") {\n");
                for (Statement s : cc.getBody().getStatements()) stmt(s, x, b, ind + "    ");
                b.append(ind).append("}");
                x.pop();
            }
        }
        b.append('\n');
    }

    static void switchStmt(SwitchStmt sw, Tx x, StringBuilder b, String ind) {
        E sel = expr(sw.getSelector(), x);
        if (!sel.t.isIntegral()) throw fail("switch on " + (sel.t.isPrim() ? sel.t.prim : "a reference"), sw);
        b.append(ind).append("switch (").append(sel.c).append(") {\n");
        x.push();   // Java: one scope for the whole switch block
        for (SwitchEntry en : sw.getEntries()) {
            if (en.getType() != SwitchEntry.Type.STATEMENT_GROUP) throw fail("arrow switch", sw);
            if (en.getLabels().isEmpty()) b.append(ind).append("default:\n");
            for (Expression l : en.getLabels()) b.append(ind).append("case ").append(caseLabel(l, x)).append(":\n");
            boolean decl = false;
            for (Statement s : en.getStatements())
                if (s instanceof ExpressionStmt && ((ExpressionStmt) s).getExpression() instanceof VariableDeclarationExpr) decl = true;
            if (decl) {
                b.append(ind).append("    {\n");
                for (Statement s : en.getStatements()) stmt(s, x, b, ind + "        ");
                b.append(ind).append("    }\n");
            } else {
                for (Statement s : en.getStatements()) stmt(s, x, b, ind + "    ");
            }
        }
        x.pop();
        b.append(ind).append("}\n");
    }

    static String caseLabel(Expression l, Tx x) {
        Object v = constValue(l, x);
        if (v == null) throw fail("non-constant case label", l);
        if (v instanceof Character) return Integer.toString((int) (Character) v);
        if (v instanceof Integer) return intLit((Integer) v);
        throw fail("case label type", l);
    }

    // ---- evaluation order --------------------------------------------------------
    //
    // Java evaluates operands left to right. C++11 leaves the operands of most operators, of
    // assignments, of [] and the arguments of calls unsequenced (UB when one modifies what
    // another reads) or indeterminately sequenced (unspecified order: GCC evaluates arguments
    // right to left). Where operands of one node conflict, the earlier ones are evaluated into
    // typed temporaries inside an immediately invoked lambda, which sequences them exactly at
    // that point (also inside loop conditions and && / ||).

    static boolean pureCall(MethodCallExpr mc) {
        if (mc.getScope().isPresent() && mc.getScope().get() instanceof NameExpr
                && ((NameExpr) mc.getScope().get()).getNameAsString().equals("Math")) return true;
        // a static rt4 method that only computes from its arguments
        Optional<ClassOrInterfaceDeclaration> cd = mc.findAncestor(ClassOrInterfaceDeclaration.class);
        if (!cd.isPresent()) return false;
        TypeInfo ctx = null;
        for (TypeInfo t : types.values()) if (t.decl == cd.get()) ctx = t;
        if (ctx == null) return false;
        TypeInfo owner;
        if (!mc.getScope().isPresent()) owner = ctx;
        else if (mc.getScope().get() instanceof NameExpr) owner = typeByName(((NameExpr) mc.getScope().get()).getNameAsString(), ctx);
        else return false;
        if (owner == null) return false;
        boolean any = false;
        for (MethodInfo m : owner.methods) {
            if (!m.javaName.equals(mc.getNameAsString())) continue;
            any = true;
            if (!pureMethod(m)) return false;
        }
        return any;
    }

    static final Map<MethodInfo, Boolean> pureMemo = new HashMap<>();

    // static, no field access except constants, no allocation, no writes except to its own locals,
    // and only pure calls
    static boolean pureMethod(MethodInfo m) {
        Boolean b = pureMemo.get(m);
        if (b != null) return b;
        pureMemo.put(m, false);   // recursion: assume impure
        boolean r = m.isStatic && !m.isSync && m.decl.getBody().isPresent() && pureBody(m);
        pureMemo.put(m, r);
        return r;
    }

    static boolean pureBody(MethodInfo m) {
        BlockStmt body = m.decl.getBody().get();
        Set<String> locals = new HashSet<>(m.javaParamNames);
        for (VariableDeclarator v : body.findAll(VariableDeclarator.class)) locals.add(v.getNameAsString());
        if (!body.findAll(ObjectCreationExpr.class).isEmpty() || !body.findAll(ArrayCreationExpr.class).isEmpty()) return false;
        if (!body.findAll(ThrowStmt.class).isEmpty() || !body.findAll(ArrayAccessExpr.class).isEmpty()) return false;
        for (AssignExpr a : body.findAll(AssignExpr.class))
            if (!(a.getTarget() instanceof NameExpr) || !locals.contains(((NameExpr) a.getTarget()).getNameAsString())) return false;
        for (UnaryExpr u : body.findAll(UnaryExpr.class)) {
            String o = u.getOperator().asString();
            if ((o.equals("++") || o.equals("--"))
                    && (!(u.getExpression() instanceof NameExpr) || !locals.contains(((NameExpr) u.getExpression()).getNameAsString()))) return false;
        }
        for (NameExpr n : body.findAll(NameExpr.class)) {
            String nm = n.getNameAsString();
            if (locals.contains(nm)) continue;
            FieldInfo f = lookupField(nm, m.owner);
            if (f != null && !(f.isStatic && f.isFinal && f.constValue != null)) return false;
        }
        for (FieldAccessExpr fa : body.findAll(FieldAccessExpr.class)) {
            TypeInfo ot = typeByName(fa.getScope().toString(), m.owner);
            FieldInfo f = ot == null ? null : lookupFieldIn(fa.getNameAsString(), ot);
            if (f == null || !(f.isStatic && f.isFinal && f.constValue != null)) return false;
        }
        for (MethodCallExpr c : body.findAll(MethodCallExpr.class)) if (!pureCall(c)) return false;
        return true;
    }

    static String effectKey(Expression e) {
        if (e instanceof EnclosedExpr) return effectKey(((EnclosedExpr) e).getInner());
        if (e instanceof NameExpr) return ((NameExpr) e).getNameAsString();
        if (e instanceof FieldAccessExpr) return ((FieldAccessExpr) e).getNameAsString();
        if (e instanceof ArrayAccessExpr) return "[]" + effectKey(((ArrayAccessExpr) e).getName());
        return "?";
    }

    static final class Effects {
        boolean impure;
        final Set<String> reads = new HashSet<>(), writes = new HashSet<>();
    }

    static Effects effects(Expression e) {
        Effects f = new Effects();
        for (AssignExpr a : e.findAll(AssignExpr.class)) { f.impure = true; f.writes.add(effectKey(a.getTarget())); }
        for (UnaryExpr u : e.findAll(UnaryExpr.class)) {
            String o = u.getOperator().asString();
            if (o.equals("++") || o.equals("--")) { f.impure = true; f.writes.add(effectKey(u.getExpression())); }
        }
        for (MethodCallExpr mc : e.findAll(MethodCallExpr.class)) if (!pureCall(mc)) f.impure = true;
        if (!e.findAll(ObjectCreationExpr.class).isEmpty()) f.impure = true;
        for (NameExpr n : e.findAll(NameExpr.class)) f.reads.add(n.getNameAsString());
        for (FieldAccessExpr fa : e.findAll(FieldAccessExpr.class)) f.reads.add(fa.getNameAsString());
        for (ArrayAccessExpr aa : e.findAll(ArrayAccessExpr.class)) f.reads.add("[]" + effectKey(aa.getName()));
        return f;
    }

    static boolean meets(Set<String> a, Set<String> b) {
        for (String k : a) if (b.contains(k)) return true;
        return false;
    }

    static final class Seq {
        final Tx x;
        final boolean[] cap;
        final List<String> decls = new ArrayList<>();

        Seq(Tx x, List<? extends Expression> ops) {
            this.x = x;
            int n = ops.size();
            cap = new boolean[n];
            if (n < 2) return;
            Effects[] f = new Effects[n];
            for (int i = 0; i < n; i++) f[i] = effects(ops.get(i));
            int last = -1;
            for (int i = 0; i < n; i++)
                for (int j = i + 1; j < n; j++)
                    if ((f[i].impure && f[j].impure) || meets(f[i].writes, f[j].reads) || meets(f[i].reads, f[j].writes)) {
                        cap[i] = true;
                        last = Math.max(last, i);
                    }
            // everything Java evaluates before a captured operand is evaluated before it here too,
            // except values no later operand can change (literals, locals it does not write)
            for (int i = 0; i < last; i++) {
                if (cap[i]) continue;
                Expression o = ops.get(i);
                while (o instanceof EnclosedExpr) o = ((EnclosedExpr) o).getInner();
                if (o instanceof LiteralExpr || o instanceof ThisExpr) continue;
                boolean writtenLater = false;
                for (int j = i + 1; j < n; j++) if (meets(f[i].reads, f[j].writes)) writtenLater = true;
                if (o instanceof NameExpr && x.local(((NameExpr) o).getNameAsString()) != null && !writtenLater) continue;
                if (!f[i].impure && f[i].reads.isEmpty()) continue;
                cap[i] = true;
            }
        }

        boolean any() {
            for (boolean b : cap) if (b) return true;
            return false;
        }

        E take(int k, E e) {
            if (k >= cap.length || !cap[k] || e.t == null || e.isThis || e.t.kind == JT.NULL || e.t.kind == JT.VOID) return e;
            String n = "seq" + (++x.seqN);
            decls.add(cpp(e.t, x.t) + " " + n + " = " + e.c + ";");
            return new E(n, e.t);
        }

        List<E> takeAll(int off, List<E> es) {
            List<E> r = new ArrayList<>();
            for (int i = 0; i < es.size(); i++) r.add(take(off + i, es.get(i)));
            return r;
        }

        E wrap(E r) {
            if (decls.isEmpty()) return r;
            String body = String.join(" ", decls);
            if (r.t == null || r.t.kind == JT.VOID) return new E("[&]() { " + body + " " + r.c + "; }()", r.t);
            return new E("[&]() -> " + cpp(r.t, x.t) + " { " + body + " return " + r.c + "; }()", r.t);
        }
    }

    // ---- expressions -------------------------------------------------------------

    static String cond(Expression e, Tx x) {
        E c = expr(e, x);
        if (!c.t.isBool()) throw fail("non-boolean condition", e);
        return c.c;
    }

    // an expression evaluated for its side effects
    static String exprStmt(Expression e, Tx x) {
        return expr(e, x).c;
    }

    // Constant value of an expression (Java constant expression), or null.
    static Object constValue(Expression e, Tx x) {
        for (NameExpr ne : e.findAll(NameExpr.class)) if (x.local(ne.getNameAsString()) != null) return null;
        if (e instanceof NameExpr && x.local(((NameExpr) e).getNameAsString()) != null) return null;
        try {
            return eval(e, x.t, new HashSet<FieldInfo>());
        } catch (NotConst | RuntimeException ex) {
            return null;
        }
    }

    static List<E> args(NodeList<Expression> in, Tx x) {
        List<E> r = new ArrayList<>();
        for (Expression a : in) {
            if (a instanceof ArrayInitializerExpr || a instanceof LambdaExpr || a instanceof MethodReferenceExpr) throw fail("argument kind", a);
            r.add(expr(a, x));
        }
        return r;
    }

    // T[] passed as Object[] or as B[] (T an rt4 class, B an rt4 superclass of T): Java shares the
    // array; C++ element types differ, so the call gets a temporary copy that writes changed elements
    // back after the call (jvm::CovariantArray). Only for arguments: the callee must not keep the array.
    static boolean covariantObjectArray(JT from, JT to) {
        if (from.kind != JT.ARRAY || to.kind != JT.ARRAY || from.elem.rt4() == null) return false;
        if (to.elem.isObject()) return true;
        return to.elem.rt4() != null && to.elem.rt4() != from.elem.rt4() && isSubclass(from.elem.rt4(), to.elem.rt4());
    }

    static String joinArgs(List<E> args, List<String> cppTypes, List<JT> javaTypes, boolean overloaded, Tx x) {
        List<String> out = new ArrayList<>();
        for (int i = 0; i < args.size(); i++) {
            E a = args.get(i);
            if (covariantObjectArray(a.t, javaTypes.get(i))) {
                x.include(a.t.elem.rt4());
                JT base = javaTypes.get(i).elem;
                String baseArg = base.isObject() ? "" : ", " + base.rt4().cppName;
                if (!base.isObject()) x.include(base.rt4());
                out.add("jvm::CovariantArray<" + a.t.elem.rt4().cppName + baseArg + ">(" + a.c + ")");
            } else out.add(coerce(a, javaTypes.get(i), overloaded, x));
        }
        return String.join(", ", out);
    }

    // Convert an expression for an assignment/argument/return context of type `to`.
    static boolean isBoxedInt(JT t) { return "java.lang.Integer".equals(t.ext()); }

    static String coerce(E e, JT to, boolean explicit, Tx x) {
        if (to.isPrim() && isBoxedInt(e.t) && !to.isBool()) return coerce(new E(paren(e.c) + "->value", JT.INT), to, explicit, x);   // unboxing
        if (e.t.is("int") && (to.isObject() || isBoxedInt(to)))   // autoboxing
            return to.isObject() ? "jvm::Ref<jvm::JObject>(jvm::boxInt(" + e.c + "))" : "jvm::boxInt(" + e.c + ")";
        if (to.isPrim()) {
            if (!e.t.isPrim()) throw new Untranslatable("boxing");
            if (e.t.prim.equals(to.prim)) return e.c;
            if (to.isBool() || e.t.isBool()) throw new Untranslatable("boolean conversion");
            if (e.t.isFloating() && to.isIntegral()) throw new Untranslatable("implicit float->int");
            return "(" + cpp(to, x.t) + ")" + paren(e.c);
        }
        if (e.t.kind == JT.NULL) return explicit ? cpp(to, x.t) + "()" : "nullptr";
        if (e.t.isPrim()) throw new Untranslatable("boxing");
        if (to.isObject() && e.t.kind == JT.ARRAY) return e.c + ".toObject()";
        if (to.kind == JT.ARRAY && e.t.kind == JT.ARRAY && !sameJT(e.t, to, x.t)) throw new Untranslatable("array covariance (" + cpp(e.t, x.t) + " as " + cpp(to, x.t) + ")");
        if (to.isString() != e.t.isString()) throw new Untranslatable("String conversion");
        if (e.isThis) return cpp(to, x.t) + "(" + e.c + ")";
        if (explicit && !sameJT(e.t, to, x.t)) return cpp(to, x.t) + "(" + e.c + ")";
        return e.c;
    }

    static String paren(String c) {
        return isSimple(c) ? c : "(" + c + ")";
    }

    static boolean isSimple(String c) {
        if (c.matches("[A-Za-z_][A-Za-z_0-9:]*|-?[0-9][0-9A-Za-z_.]*")) return true;
        if (c.startsWith("(") && matchingParen(c, 0) == c.length() - 1) return true;
        // a call / member chain without top-level operators
        int depth = 0;
        for (int i = 0; i < c.length(); i++) {
            char ch = c.charAt(i);
            if (ch == '(' || ch == '[' || ch == '{') depth++;
            else if (ch == ')' || ch == ']' || ch == '}') depth--;
            else if (depth == 0) {
                if (ch == '"' ) return false;
                if (Character.isLetterOrDigit(ch) || ch == '_' || ch == ':' || ch == '.') continue;
                if (ch == '-' && i + 1 < c.length() && c.charAt(i + 1) == '>') { i++; continue; }
                if (ch == '<' || ch == '>') continue;   // template arguments
                return false;
            }
        }
        return true;
    }

    static int matchingParen(String c, int open) {
        int depth = 0;
        boolean str = false;
        for (int i = open; i < c.length(); i++) {
            char ch = c.charAt(i);
            if (str) { if (ch == '\\') i++; else if (ch == '"') str = false; continue; }
            if (ch == '"') str = true;
            else if (ch == '(') depth++;
            else if (ch == ')') { depth--; if (depth == 0) return i; }
        }
        return -1;
    }

    // expression with a known target type (array initializers need it)
    static String exprTo(Expression e, JT to, Tx x) {
        if (e instanceof ArrayInitializerExpr) return arrayInit((ArrayInitializerExpr) e, to, x);
        E v = expr(e, x);
        if (to.isPrim() && v.t.isPrim() && !v.t.prim.equals(to.prim)) {
            // constants may narrow in assignments (byte b = 5; char c = 65;)
            if (v.t.isFloating() && to.isIntegral()) throw fail("implicit float->int", e);
            return "(" + cpp(to, x.t) + ")" + paren(v.c);
        }
        if (v.t.kind == JT.CLASS && to.kind == JT.CLASS && v.t.rt4() != null && to.rt4() != null && v.t.rt4() != to.rt4())
            return v.isThis ? cpp(to, x.t) + "(" + v.c + ")" : v.c;
        return coerce(v, to, false, x);
    }

    static String arrayInit(ArrayInitializerExpr ai, JT to, Tx x) {
        if (to.kind != JT.ARRAY) throw fail("array initializer for a non-array", ai);
        if (ai.getValues().isEmpty()) return cpp(to, x.t) + "(0)";
        List<String> vals = new ArrayList<>();
        for (Expression v : ai.getValues()) vals.add(exprTo(v, to.elem, x));
        return cpp(to, x.t) + "{" + String.join(", ", vals) + "}";
    }

    static E expr(Expression e, Tx x) {
        if (e instanceof EnclosedExpr) {
            E in = expr(((EnclosedExpr) e).getInner(), x);
            if (in.typeRef != null || in.extType != null) return in;
            E r = new E("(" + in.c + ")", in.t);
            return r;
        }
        if (e instanceof IntegerLiteralExpr) {
            Number n = ((IntegerLiteralExpr) e).asNumber();
            if (n instanceof Long) throw fail("2147483648 outside unary minus", e);
            return new E(intLitText(((IntegerLiteralExpr) e).getValue(), n.intValue()), JT.INT);
        }
        if (e instanceof LongLiteralExpr) {
            Number n = ((LongLiteralExpr) e).asNumber();
            if (n instanceof BigInteger) throw fail("2^63 outside unary minus", e);
            return new E(longLit(n.longValue()), JT.LONG);
        }
        if (e instanceof DoubleLiteralExpr) {
            String v = ((DoubleLiteralExpr) e).getValue().replace("_", "");
            char last = Character.toLowerCase(v.charAt(v.length() - 1));
            if (last == 'f') return new E(floatLit(Float.parseFloat(v)), JT.FLOAT);
            return new E(doubleLit(Double.parseDouble(v)), JT.DOUBLE);
        }
        if (e instanceof CharLiteralExpr) {
            char ch = ((CharLiteralExpr) e).asChar();
            String c = ch >= 0x20 && ch < 0x7f && ch != '\'' && ch != '\\' && ch != '?' ? "(jchar)'" + ch + "'" : "(jchar)" + (int) ch;
            return new E(c, JT.CHAR);
        }
        if (e instanceof StringLiteralExpr) return new E("jvm::String(" + stringLit(((StringLiteralExpr) e).asString()) + ")", JT.string());
        if (e instanceof BooleanLiteralExpr) return new E(((BooleanLiteralExpr) e).getValue() ? "true" : "false", JT.BOOL);
        if (e instanceof NullLiteralExpr) return new E("nullptr", JT.NUL);
        if (e instanceof NameExpr) return name((NameExpr) e, x);
        if (e instanceof ThisExpr) {
            if (((ThisExpr) e).getTypeName().isPresent()) throw fail("Outer.this", e);
            if (x.isStatic) throw fail("this in static", e);
            x.thisAsValue = true;
            E r = new E("this", JT.cls(Ref.ofRt4(x.t)));
            r.isThis = true;
            return r;
        }
        if (e instanceof FieldAccessExpr) return fieldAccess((FieldAccessExpr) e, x);
        if (e instanceof ArrayAccessExpr) {
            ArrayAccessExpr aa = (ArrayAccessExpr) e;
            Seq seq = new Seq(x, Arrays.asList(aa.getName(), aa.getIndex()));
            E a = seq.take(0, expr(aa.getName(), x));
            if (a.t == null || a.t.kind != JT.ARRAY) throw fail("indexing a non-array", e);
            E i = seq.take(1, expr(aa.getIndex(), x));
            if (!i.t.isIntegral() || i.t.is("long")) throw fail("array index type", e);
            return seq.wrap(new E(a.c + "[" + i.c + "]", a.t.elem));
        }
        if (e instanceof MethodCallExpr) return call((MethodCallExpr) e, x);
        if (e instanceof ObjectCreationExpr) return creation((ObjectCreationExpr) e, x);
        if (e instanceof ArrayCreationExpr) return arrayCreation((ArrayCreationExpr) e, x);
        if (e instanceof CastExpr) return cast((CastExpr) e, x);
        if (e instanceof InstanceOfExpr) {
            InstanceOfExpr io = (InstanceOfExpr) e;
            if (io.getPattern().isPresent()) throw fail("instanceof pattern", e);
            E v = expr(io.getExpression(), x);
            JT ty = jt(io.getType(), x.t);
            if (ty.kind == JT.ARRAY) {
                if (!v.t.isObject()) throw fail("instanceof array on non-Object", e);
                return new E(cpp(ty, x.t) + "::isInstance(" + v.c + ")", JT.BOOL);
            }
            if (isBoxedInt(ty)) return new E("jvm::instanceOf<jvm::JInteger>(" + v.c + ")", JT.BOOL);
            if (ty.rt4() == null) throw fail("instanceof " + io.getType(), e);
            x.include(ty.rt4());
            return new E("jvm::instanceOf<" + ty.rt4().cppName + ">(" + v.c + ")", JT.BOOL);
        }
        if (e instanceof ConditionalExpr) return conditional((ConditionalExpr) e, x);
        if (e instanceof BinaryExpr) return binary((BinaryExpr) e, x);
        if (e instanceof UnaryExpr) return unary((UnaryExpr) e, x);
        if (e instanceof AssignExpr) return assign((AssignExpr) e, x);
        throw fail("expression " + e.getClass().getSimpleName(), e);
    }

    static String intLitText(String text, int v) {
        String t = text.replace("_", "");
        if (v >= 0 && (t.startsWith("0x") || t.startsWith("0X"))) return t;
        return intLit(v);
    }

    static E name(NameExpr ne, Tx x) {
        String n = ne.getNameAsString();
        Local l = x.local(n);
        if (l != null) return new E(l.cpp, l.type);
        FieldInfo f = lookupField(n, x.t);
        if (f != null) return fieldE(f, null, x, ne);
        Ref r = resolveSimpleQuiet(n, x.t);
        if (r != null && r.rt4 != null) return typeE(r.rt4);
        if (Character.isUpperCase(n.charAt(0))) {
            Ref er = resolveSimple(n, x.t);
            if (er.ext != null) return extE(er.ext);
        }
        throw fail("unresolved name " + n, ne);
    }

    // access to field f; scope is the translated object expression, or null for this/static
    static E fieldE(FieldInfo f, E scope, Tx x, Node n) {
        JT ty = x.need(jt(f.type, f.owner));
        if (f.isStatic) {
            x.include(f.owner);
            return new E(f.owner.cppName + "::" + f.cppName, ty);
        }
        if (scope == null) {
            if (x.isStatic) throw fail("instance field " + f.javaName + " in a static context", n);
            if (!isSubclass(x.t, f.owner)) throw fail("outer instance field " + f.javaName, n);
            return new E("this->" + f.cppName, ty);
        }
        x.include(f.owner);
        return new E((scope.isThis ? "this" : scope.c) + "->" + f.cppName, ty);
    }

    static E fieldAccess(FieldAccessExpr fa, Tx x) {
        String n = fa.getNameAsString();
        Expression sc = fa.getScope();
        if (sc instanceof ThisExpr && !((ThisExpr) sc).getTypeName().isPresent()) {
            if (x.isStatic) throw fail("this in static", fa);
            FieldInfo f = lookupFieldIn(n, x.t);
            if (f == null) throw fail("no field " + n, fa);
            if (f.isStatic) return fieldE(f, null, x, fa);
            return new E("this->" + f.cppName, x.need(jt(f.type, f.owner)));
        }
        if (sc instanceof SuperExpr) {
            TypeInfo st = x.t.superType();
            FieldInfo f = st == null ? null : lookupFieldIn(n, st);
            if (f == null) throw fail("super field " + n, fa);
            if (f.isStatic) return fieldE(f, null, x, fa);
            return new E("this->" + f.cppName, jt(f.type, f.owner));
        }
        E s = expr(sc, x);
        if (s.typeRef != null) {
            FieldInfo f = lookupFieldIn(n, s.typeRef);
            if (f != null) {
                if (!f.isStatic) throw fail("instance field through a type", fa);
                return fieldE(f, null, x, fa);
            }
            TypeInfo nested = types.get(s.typeRef.javaName + "." + n);
            if (nested != null) return typeE(nested);
            throw fail("no static field " + n + " in " + s.typeRef.javaName, fa);
        }
        if (s.extType != null) {
            Object c = libraryConstant(s.extType.substring(s.extType.lastIndexOf('.') + 1), n);
            if (c != null) return new E(literalOf(c), c instanceof Integer ? JT.INT : c instanceof Long ? JT.LONG
                    : c instanceof Float ? JT.FLOAT : c instanceof Double ? JT.DOUBLE : c instanceof Character ? JT.CHAR : JT.INT);
            Api api = apiPick("sfield", s.extType, n, new ArrayList<E>(), x);
            if (api != null) return apiApply(api, null, new ArrayList<E>(), x);
            throw fail("JDK field " + s.extType + "." + n, fa);
        }
        if (s.t.kind == JT.ARRAY && n.equals("length")) return new E(s.c + ".length()", JT.INT);
        if (s.t.rt4() != null) {
            FieldInfo f = lookupFieldIn(n, s.t.rt4());
            if (f == null) throw fail("no field " + n + " in " + s.t.rt4().javaName, fa);
            if (f.isStatic) return fieldE(f, null, x, fa);
            return fieldE(f, s, x, fa);
        }
        if (s.t.ext() != null) {
            Api api = apiPick("field", s.t.ext(), n, new ArrayList<E>(), x);
            if (api != null) return apiApply(api, s.c, new ArrayList<E>(), x);
        }
        throw fail("field access on " + (s.t.kind == JT.CLASS ? (s.t.ext() != null ? s.t.ext() : "String/Object") : "?"), fa);
    }

    // ---- calls ---------------------------------------------------------------------

    static List<MethodInfo> candidates(TypeInfo t, String name) {
        List<MethodInfo> out = new ArrayList<>();
        List<TypeInfo> chain = new ArrayList<>();
        chain.add(t);
        chain.addAll(rt4Ancestors(t));
        Set<String> seen = new HashSet<>();
        for (TypeInfo c : chain)
            for (MethodInfo m : c.methods)
                if (m.javaName.equals(name) && seen.add(m.cppName + m.paramTypes)) out.add(m);
        return out;
    }

    static MethodInfo pick(List<MethodInfo> cands, List<E> args, Node n, Tx x) {
        MethodInfo best = null;
        int bestScore = -1;
        boolean tie = false;
        for (MethodInfo m : cands) {
            if (m.decl.getParameters().size() != args.size()) continue;
            List<JT> ps = methodParamJTs(m);
            int sc = 0;
            for (int i = 0; i < args.size() && sc >= 0; i++) {
                int s = score(args.get(i).t, ps.get(i), x.t);
                sc = s < 0 ? -1 : sc + s;
            }
            if (sc < 0) continue;
            if (sc > bestScore) { best = m; bestScore = sc; tie = false; }
            else if (sc == bestScore) tie = true;
        }
        if (best == null) throw fail("no matching method", n);
        if (tie) throw fail("ambiguous overload", n);
        return best;
    }

    static CtorInfo pickCtor(TypeInfo t, List<E> args, Node n) {
        if (t.ctors.isEmpty() && args.isEmpty()) {   // Java's implicit default constructor (synthesized later)
            CtorInfo c = new CtorInfo();
            c.owner = t;
            return c;
        }
        CtorInfo best = null;
        int bestScore = -1;
        boolean tie = false;
        for (CtorInfo c : t.ctors) {
            int np = c.decl == null ? 0 : c.decl.getParameters().size();
            if (np != args.size()) continue;
            List<JT> ps = ctorParamJTs(c);
            int sc = 0;
            for (int i = 0; i < args.size() && sc >= 0; i++) {
                int s = score(args.get(i).t, ps.get(i), t);
                sc = s < 0 ? -1 : sc + s;
            }
            if (sc < 0) continue;
            if (sc > bestScore) { best = c; bestScore = sc; tie = false; }
            else if (sc == bestScore) tie = true;
        }
        if (best == null) throw fail("no matching constructor of " + t.javaName, n);
        if (tie) throw fail("ambiguous constructor", n);
        return best;
    }

    static boolean overloaded(MethodInfo m) {
        int n = 0;
        for (MethodInfo o : candidates(m.owner, m.javaName)) if (o.decl.getParameters().size() == m.decl.getParameters().size()) n++;
        return n > 1;
    }

    static E invoke(MethodInfo m, String prefix, List<E> args, Tx x) {
        List<JT> pjts = methodParamJTs(m);
        // a Ref<T> parameter (or return value) is constructed/destroyed here: T must be complete
        for (JT pj : pjts) if (pj != null && pj.rt4() != null) x.include(pj.rt4());
        String a = joinArgs(args, m.paramTypes, pjts, overloaded(m), x);
        JT rt = x.need(jt(m.decl.getType(), m.owner));
        if (rt.rt4() != null) x.include(rt.rt4());
        String c = prefix + m.cppName + "(" + a + ")";
        if (m.coveriantNote != null && rt.rt4() != null) c = "jvm::jcast<" + rt.rt4().cppName + ">(" + c + ")";
        return new E(c, rt);
    }

    static E call(MethodCallExpr mc, Tx x) {
        List<Expression> ops = new ArrayList<>();
        boolean scoped = mc.getScope().isPresent() && !(mc.getScope().get() instanceof SuperExpr) && !(mc.getScope().get() instanceof ThisExpr);
        if (scoped) ops.add(mc.getScope().get());
        ops.addAll(mc.getArguments());
        Seq seq = new Seq(x, ops);
        return seq.wrap(callCore(mc, x, seq, scoped ? 1 : 0));
    }

    static E callCore(MethodCallExpr mc, Tx x, Seq seq, int off) {
        String name = mc.getNameAsString();
        if ((name.equals("wait") && mc.getArguments().size() <= 1) || ((name.equals("notify") || name.equals("notifyAll")) && mc.getArguments().isEmpty())) {
            Expression target = mc.getScope().isPresent() ? mc.getScope().get() : new ThisExpr();
            List<E> args = seq.takeAll(off, args(mc.getArguments(), x));
            String mon = monitorOf(target, x);
            String a = args.isEmpty() ? "" : "(jlong)" + paren(args.get(0).c);
            return new E(mon + "." + name + "(" + a + ")", JT.VOID_T);
        }
        if (!mc.getScope().isPresent()) {
            List<E> args = seq.takeAll(off, args(mc.getArguments(), x));
            for (TypeInfo c = x.t; c != null; c = c.outer) {
                List<MethodInfo> cands = candidates(c, name);
                if (cands.isEmpty()) continue;
                MethodInfo m = pick(cands, args, mc, x);
                if (m.isStatic) { x.include(m.owner); return invoke(m, m.owner.cppName + "::", args, x); }
                if (c != x.t) throw fail("outer instance method", mc);
                if (x.isStatic) throw fail("instance method in a static context", mc);
                return invoke(m, "this->", args, x);
            }
            if (!x.isStatic)
                for (String sup : extSupers(x.t)) {
                    Api api = apiPick("method", sup, name, args, x);
                    if (api != null) return apiApply(api, "this", args, x);
                }
            throw fail("unresolved method " + name, mc);
        }
        Expression sc = mc.getScope().get();
        if (sc instanceof SuperExpr) {
            TypeInfo st = x.t.superType();
            // Object.finalize() does nothing (finalize itself runs from the C++ destructor)
            if (name.equals("finalize") && mc.getArguments().isEmpty() && (st == null || candidates(st, name).isEmpty()))
                return new E("(void)0", JT.VOID_T);
            if (st == null) throw fail("super call to a JDK class", mc);
            List<E> args = seq.takeAll(off, args(mc.getArguments(), x));
            MethodInfo m = pick(candidates(st, name), args, mc, x);
            x.include(m.owner);
            return invoke(m, st.cppName + "::", args, x);
        }
        if (sc instanceof ThisExpr && !((ThisExpr) sc).getTypeName().isPresent()) {
            if (x.isStatic) throw fail("this in static", mc);
            List<E> args = seq.takeAll(off, args(mc.getArguments(), x));
            MethodInfo m = pick(candidates(x.t, name), args, mc, x);
            if (m.isStatic) return invoke(m, m.owner.cppName + "::", args, x);
            return invoke(m, "this->", args, x);
        }
        E s = seq.take(0, expr(sc, x));
        if (s.typeRef != null) {
            List<E> args = seq.takeAll(off, args(mc.getArguments(), x));
            MethodInfo m = pick(candidates(s.typeRef, name), args, mc, x);
            if (!m.isStatic) throw fail("instance method through a type", mc);
            x.include(m.owner);
            return invoke(m, m.owner.cppName + "::", args, x);
        }
        if (s.extType != null) return jdkStatic(s.extType, name, seq.takeAll(off, args(mc.getArguments(), x)), mc, x);
        if (s.t.kind == JT.ARRAY) {
            if (name.equals("clone") && mc.getArguments().isEmpty()) return new E(s.c + ".clone()", s.t);
            throw fail("array method " + name, mc);
        }
        if (s.t.isString()) {
            List<E> args = seq.takeAll(off, args(mc.getArguments(), x));
            if (name.equals("equals") && args.size() == 1 && args.get(0).t.isString()) return new E("(" + s.c + " == " + args.get(0).c + ")", JT.BOOL);
            Api api = apiPick("method", "java.lang.String", name, args, x);
            if (api != null) return apiApply(api, s.c, args, x);
            throw fail("String." + name, mc);
        }
        if (s.t.rt4() != null) {
            List<E> args = seq.takeAll(off, args(mc.getArguments(), x));
            List<MethodInfo> cands = candidates(s.t.rt4(), name);
            if (cands.isEmpty()) {
                for (String sup : extSupers(s.t.rt4())) {
                    Api api = apiPick("method", sup, name, args, x);
                    if (api != null) { x.include(s.t.rt4()); return apiApply(api, s.isThis ? "this" : s.c, args, x); }
                }
                throw fail("method " + name + " not in " + s.t.rt4().javaName + " (JDK superclass?)", mc);
            }
            MethodInfo m = pick(cands, args, mc, x);
            x.include(s.t.rt4());
            x.include(m.owner);
            if (m.isStatic) return invoke(m, m.owner.cppName + "::", args, x);
            return invoke(m, (s.isThis ? "this" : s.c) + "->", args, x);
        }
        if ("jvm.exception".equals(s.t.ext()) && name.equals("printStackTrace") && mc.getArguments().isEmpty())
            return new E("jvm::printStackTrace(" + s.c + ")", JT.VOID_T);
        if ("java.util.Random".equals(s.t.ext())) {
            List<E> args = seq.takeAll(off, args(mc.getArguments(), x));
            if (name.equals("nextInt") && args.size() <= 1) return new E(s.c + "->nextInt(" + (args.isEmpty() ? "" : args.get(0).c) + ")", JT.INT);
            if (name.equals("setSeed") && args.size() == 1 && args.get(0).t.isIntegral())
                return new E(s.c + "->setSeed((jlong)" + paren(args.get(0).c) + ")", JT.VOID_T);
        }
        if (s.t.ext() != null) {
            List<E> args = seq.takeAll(off, args(mc.getArguments(), x));
            Api api = apiPick("method", s.t.ext(), name, args, x);
            if (api != null) return apiApply(api, s.c, args, x);
        }
        throw fail("call " + name + " on " + (s.t.ext() != null ? s.t.ext() : s.t.isObject() ? "Object" : "?"), mc);
    }


    // ---- JDK API table (tools/java2cpp/jdk-api.txt) ---------------------------------
    // JDK members with a C++ implementation (src/jvm, src/platform). Each line declares one:
    //   method <owner> <name>(<param types>) <return type> [= <template>]   default: $this->name($args)
    //   static <owner> <name>(<param types>) <return type> [= <template>]   default: jext::Owner::name($args)
    //   new    <owner> (<param types>) [= <template>]                       default: jvm::jnew<jext::Owner>($args)
    //   field  <owner> <name> <type> [= <template>]                         default: $this->name
    //   sfield <owner> <name> <type> [= <template>]                         default: jext::Owner::name
    // Types are Java names: primitives, String, Object, fully qualified classes, T[].
    // Templates use $this, $0..$9 (arguments converted to the declared parameter types) and $args.
    static final class Api {
        String kind, owner, name, tmpl;
        List<JT> params = new ArrayList<>();
        JT ret;
    }
    static final Map<String, List<Api>> API = new HashMap<>();
    static final Map<String, String> JDK_SUPER = new HashMap<>();
    static {
        JDK_SUPER.put("java.awt.Canvas", "java.awt.Component");
        JDK_SUPER.put("java.awt.Container", "java.awt.Component");
        JDK_SUPER.put("java.awt.Window", "java.awt.Container");
        JDK_SUPER.put("java.awt.Frame", "java.awt.Window");
        JDK_SUPER.put("java.applet.Applet", "java.awt.Container");
        JDK_SUPER.put("java.awt.image.BufferedImage", "java.awt.Image");
        JDK_SUPER.put("java.awt.image.DirectColorModel", "java.awt.image.ColorModel");
        JDK_SUPER.put("java.io.DataInputStream", "java.io.InputStream");
        JDK_SUPER.put("java.io.ByteArrayInputStream", "java.io.InputStream");
        JDK_SUPER.put("java.util.GregorianCalendar", "java.util.Calendar");
        JDK_SUPER.put("java.awt.event.KeyEvent", "java.awt.event.InputEvent");
        JDK_SUPER.put("java.awt.event.MouseEvent", "java.awt.event.InputEvent");
        JDK_SUPER.put("java.awt.event.MouseWheelEvent", "java.awt.event.MouseEvent");
        JDK_SUPER.put("java.nio.ByteBuffer", "java.nio.Buffer");
        JDK_SUPER.put("java.nio.IntBuffer", "java.nio.Buffer");
        JDK_SUPER.put("java.nio.FloatBuffer", "java.nio.Buffer");
    }

    static JT apiType(String n) {
        n = n.trim();
        if (n.endsWith("[]")) return JT.array(apiType(n.substring(0, n.length() - 2)));
        switch (n) {
            case "void": return JT.VOID_T;
            case "boolean": case "byte": case "char": case "short": case "int": case "long": case "float": case "double": return JT.prim(n);
            case "String": case "java.lang.String": return JT.string();
            case "Object": case "java.lang.Object": return JT.object();
        }
        if (n.startsWith("rt4.")) return JT.cls(Ref.ofRt4(types.get(n.substring(4))));
        if (!n.contains(".")) throw new IllegalArgumentException("jdk-api.txt: unqualified type " + n);
        return JT.cls(ext(n));
    }

    static void loadApi(Path p) throws IOException {
        if (!Files.exists(p)) return;
        Pattern callP = Pattern.compile("^(method|static)\\s+(\\S+)\\s+(\\w+)\\(([^)]*)\\)\\s+(\\S+)\\s*(?:=\\s*(.*))?$");
        Pattern newP = Pattern.compile("^new\\s+(\\S+)\\s*\\(([^)]*)\\)\\s*(?:=\\s*(.*))?$");
        Pattern fieldP = Pattern.compile("^(field|sfield)\\s+(\\S+)\\s+(\\w+)\\s+(\\S+)\\s*(?:=\\s*(.*))?$");
        int ln = 0;
        for (String l : Files.readAllLines(p, StandardCharsets.UTF_8)) {
            ln++;
            if (l.trim().startsWith("#") || l.trim().isEmpty()) continue;
            Api a = new Api();
            String params = null;
            Matcher m;
            if ((m = callP.matcher(l.trim())).matches()) {
                a.kind = m.group(1); a.owner = m.group(2); a.name = m.group(3); params = m.group(4); a.ret = apiType(m.group(5)); a.tmpl = m.group(6);
            } else if ((m = newP.matcher(l.trim())).matches()) {
                a.kind = "new"; a.owner = m.group(1); a.name = "<init>"; params = m.group(2); a.ret = apiType(a.owner); a.tmpl = m.group(3);
            } else if ((m = fieldP.matcher(l.trim())).matches()) {
                a.kind = m.group(1); a.owner = m.group(2); a.name = m.group(3); a.ret = apiType(m.group(4)); a.tmpl = m.group(5);
            } else throw new IllegalArgumentException("jdk-api.txt:" + ln + ": cannot parse: " + l);
            if (params != null && !params.trim().isEmpty())
                for (String pt : params.split(",")) a.params.add(apiType(pt));
            if (a.tmpl != null) a.tmpl = a.tmpl.trim();
            API.computeIfAbsent(a.kind + " " + a.owner + "#" + a.name, k -> new ArrayList<>()).add(a);
        }
    }

    static Api apiPick(String kind, String owner, String name, List<E> args, Tx x) {
        for (String o = owner; o != null; o = JDK_SUPER.get(o)) {
            List<Api> cands = API.get(kind + " " + o + "#" + name);
            if (cands == null) continue;
            Api best = null;
            int bestScore = -1;
            for (Api a : cands) {
                if (a.params.size() != args.size()) continue;
                int sc = 0;
                for (int i = 0; i < args.size() && sc >= 0; i++) {
                    int s1 = score(args.get(i).t, a.params.get(i), x.t);
                    sc = s1 < 0 ? -1 : sc + s1;
                }
                if (sc > bestScore) { bestScore = sc; best = a; }
            }
            if (best != null) return best;
        }
        return null;
    }

    static E apiApply(Api a, String self, List<E> args, Tx x) {
        List<String> cs = new ArrayList<>();
        for (int i = 0; i < args.size(); i++) cs.add(coerce(args.get(i), a.params.get(i), true, x));
        String t = a.tmpl;
        if (t == null) {
            switch (a.kind) {
                case "method": t = "$this->" + a.name + "($args)"; break;
                case "static": t = extCpp(a.owner) + "::" + a.name + "($args)"; break;
                case "new": t = "jvm::jnew<" + extCpp(a.owner) + ">($args)"; break;
                case "field": t = "$this->" + a.name; break;
                default: t = extCpp(a.owner) + "::" + a.name; break;
            }
        }
        StringBuilder out = new StringBuilder();
        for (int i = 0; i < t.length(); i++) {
            char ch = t.charAt(i);
            if (ch == '$' && t.startsWith("$this", i)) { out.append(self); i += 4; }
            else if (ch == '$' && t.startsWith("$args", i)) { out.append(String.join(", ", cs)); i += 4; }
            else if (ch == '$' && i + 1 < t.length() && Character.isDigit(t.charAt(i + 1))) { out.append(paren(cs.get(t.charAt(i + 1) - '0'))); i++; }
            else out.append(ch);
        }
        if (a.ret.rt4() != null) x.include(a.ret.rt4());
        return new E(out.toString(), a.ret);
    }

    // The JDK classes an rt4 class extends or implements, nearest first.
    static List<String> extSupers(TypeInfo t) {
        List<String> out = new ArrayList<>();
        for (TypeInfo c = t; c != null; c = c.superType()) {
            if (c.superRef != null && c.superRef.ext != null) out.add(c.superRef.ext);
            for (Ref r : c.interfaces) if (r.ext != null) out.add(r.ext);
        }
        return out;
    }

    static E jdkStatic(String cls, String name, List<E> args, Node n, Tx x) {
        Api api = apiPick("static", cls, name, args, x);
        if (api != null) return apiApply(api, null, args, x);
        return jdkStaticBuiltin(cls, name, args, n, x);
    }

    static E jdkStaticBuiltin(String cls, String name, List<E> args, Node n, Tx x) {
        String k = cls + "." + name + "/" + args.size();
        switch (k) {
            case "java.lang.Math.abs/1": {
                JT t = unaryPromote(args.get(0).t);
                if (t.is("int")) return new E("jvm::iabs(" + args.get(0).c + ")", JT.INT);
                if (t.is("long")) return new E("jvm::labs(" + args.get(0).c + ")", JT.LONG);
                x.sysInclude("<cmath>");
                return new E("std::fabs(" + args.get(0).c + ")", t);
            }
            case "java.lang.Math.min/2":
            case "java.lang.Math.max/2": {
                JT t = binaryPromote(args.get(0).t, args.get(1).t);
                if (!args.get(0).t.isNumeric() || !args.get(1).t.isNumeric()) break;
                if (t.isFloating()) throw fail("Math.min/max on floating point (NaN/-0 rules)", n);
                x.sysInclude("<algorithm>");
                return new E("std::" + name + "<" + cpp(t, x.t) + ">(" + args.get(0).c + ", " + args.get(1).c + ")", t);
            }
            case "java.lang.Math.sqrt/1": case "java.lang.Math.sin/1": case "java.lang.Math.cos/1": case "java.lang.Math.tan/1":
            case "java.lang.Math.atan/1": case "java.lang.Math.asin/1": case "java.lang.Math.acos/1": case "java.lang.Math.exp/1":
            case "java.lang.Math.log/1": case "java.lang.Math.floor/1": case "java.lang.Math.ceil/1": case "java.lang.Math.atan2/2":
            case "java.lang.Math.pow/2": {
                x.sysInclude("<cmath>");
                List<String> a = new ArrayList<>();
                for (E e : args) a.add(e.t.is("double") ? e.c : "(jdouble)" + paren(e.c));
                return new E("std::" + name + "(" + String.join(", ", a) + ")", JT.DOUBLE);
            }
            case "java.lang.Math.random/0": return new E("jvm::mathRandom()", JT.DOUBLE);
            case "java.lang.System.arraycopy/5": {
                if (args.get(0).t.kind != JT.ARRAY || !sameJT(args.get(0).t, args.get(2).t, x.t)) throw fail("arraycopy types", n);
                return new E("jvm::arraycopy(" + args.get(0).c + ", " + args.get(1).c + ", " + args.get(2).c + ", " + args.get(3).c + ", " + args.get(4).c + ")", JT.VOID_T);
            }
            case "java.lang.System.currentTimeMillis/0": return new E("jvm::currentTimeMillis()", JT.LONG);
            case "java.lang.System.nanoTime/0": return new E("jvm::nanoTime()", JT.LONG);
            case "java.util.Arrays.fill/2":
            case "java.util.Arrays.fill/4": {
                JT a = args.get(0).t;
                if (a.kind != JT.ARRAY) break;
                String ec = cpp(a.elem, x.t);
                List<String> s = new ArrayList<>();
                for (int i = 0; i < args.size() - 1; i++) s.add(args.get(i).c);
                s.add(coerce(args.get(args.size() - 1), a.elem, true, x));
                return new E("jvm::fill<" + ec + ">(" + String.join(", ", s) + ")", JT.VOID_T);
            }
            case "java.lang.Float.floatToRawIntBits/1": case "java.lang.Float.floatToIntBits/1":
                if (name.equals("floatToIntBits")) throw fail("floatToIntBits (NaN canonicalisation)", n);
                return new E("jvm::floatToRawIntBits(" + args.get(0).c + ")", JT.INT);
            case "java.lang.Float.intBitsToFloat/1": return new E("jvm::intBitsToFloat(" + args.get(0).c + ")", JT.FLOAT);
        }
        throw fail("JDK call " + cls + "." + name, n);
    }

    // ---- allocation ------------------------------------------------------------

    static E creation(ObjectCreationExpr oc, Tx x) {
        if (oc.getAnonymousClassBody().isPresent()) throw fail("anonymous class", oc);
        if (oc.getScope().isPresent()) throw fail("qualified new", oc);
        JT ty = jt(oc.getType(), x.t);
        Seq seq = new Seq(x, oc.getArguments());
        List<E> args = seq.takeAll(0, args(oc.getArguments(), x));
        if (ty.rt4() != null) {
            TypeInfo t = ty.rt4();
            if (t.isAbstract) throw fail("new of abstract", oc);
            x.include(t);
            CtorInfo c = pickCtor(t, args, oc);
            return seq.wrap(new E("jvm::jnew<" + t.cppName + ">(" + joinArgs(args, c.paramTypes, ctorParamJTs(c), t.ctors.size() > 1, x) + ")", ty));
        }
        if (seq.any()) throw fail("argument order of a JDK constructor", oc);
        if (ty.isObject() && args.isEmpty()) return new E("jvm::jnew<jvm::JObject>()", ty);   // a lock object
        if (ty.isString()) {
            Api api = apiPick("new", "java.lang.String", "<init>", args, x);
            if (api != null) return apiApply(api, null, args, x);
        }
        if ("java.util.Random".equals(ty.ext())) {
            if (args.isEmpty()) return new E("jvm::jnew<jvm::JRandom>()", ty);
            if (args.size() == 1 && args.get(0).t.isIntegral()) return new E("jvm::jnew<jvm::JRandom>((jlong)" + paren(args.get(0).c) + ")", ty);
        }
        if (ty.ext() != null) {
            Api api = apiPick("new", ty.ext(), "<init>", args, x);
            if (api != null) return apiApply(api, null, args, x);
        }
        throw fail("new " + oc.getType(), oc);
    }

    static E arrayCreation(ArrayCreationExpr ac, Tx x) {
        JT elem = jt(ac.getElementType(), x.t);
        int levels = ac.getLevels().size();
        JT full = elem;
        for (int i = 0; i < levels; i++) full = JT.array(full);
        if (ac.getInitializer().isPresent()) return new E(arrayInit(ac.getInitializer().get(), full, x), full);
        List<String> dims = new ArrayList<>();
        List<Expression> dimExprs = new ArrayList<>();
        for (ArrayCreationLevel l : ac.getLevels()) if (l.getDimension().isPresent()) dimExprs.add(l.getDimension().get());
        if (new Seq(x, dimExprs).any()) throw fail("array dimensions with side effects", ac);
        for (ArrayCreationLevel l : ac.getLevels()) {
            if (!l.getDimension().isPresent()) break;
            E d = expr(l.getDimension().get(), x);
            if (!d.t.isIntegral() || d.t.is("long")) throw fail("array dimension type", ac);
            dims.add(d.c);
        }
        // the type of each allocated innermost-specified level
        JT inner = full;
        for (int i = 0; i < dims.size(); i++) inner = inner.elem;
        String ic = cpp(inner, x.t);
        if (dims.size() == 1) return new E(cpp(full, x.t) + "(" + dims.get(0) + ")", full);
        if (dims.size() == 2) return new E("jvm::newArray2D<" + ic + ">(" + dims.get(0) + ", " + dims.get(1) + ")", full);
        if (dims.size() == 3) return new E("jvm::newArray3D<" + ic + ">(" + dims.get(0) + ", " + dims.get(1) + ", " + dims.get(2) + ")", full);
        throw fail("array of rank " + dims.size(), ac);
    }

    // ---- casts -----------------------------------------------------------------

    static E cast(CastExpr ce, Tx x) {
        JT to = jt(ce.getType(), x.t);
        E v = expr(ce.getExpression(), x);
        if (to.isPrim() && isBoxedInt(v.t) && !to.isBool()) v = new E(paren(v.c) + "->value", JT.INT);   // (int) boxed
        if (to.isString() && v.t.isObject())   // a String stored as an Object (jvm::JStringBox)
            return new E("jvm::jcast<jvm::JStringBox>(" + v.c + ")->value", to);
        if (isBoxedInt(to)) {
            if (isBoxedInt(v.t)) return v;
            if (v.t.is("int")) return new E("jvm::boxInt(" + v.c + ")", to);
            if (v.t.isObject()) return new E("jvm::jcast<jvm::JInteger>(" + v.c + ")", to);
            throw fail("cast to Integer from " + cpp(v.t, x.t), ce);
        }
        if (to.isPrim()) {
            if (!v.t.isPrim()) throw fail("unboxing cast", ce);
            if (to.isBool() || v.t.isBool()) {
                if (to.isBool() && v.t.isBool()) return v;
                throw fail("boolean cast", ce);
            }
            String tc = cpp(to, x.t);
            if (v.t.isFloating() && to.isIntegral()) {
                String f = v.t.is("float") ? "f" : "d";
                if (to.is("long")) return new E("jvm::" + f + "2l(" + v.c + ")", to);
                String i = "jvm::" + f + "2i(" + v.c + ")";
                return new E(to.is("int") ? i : "(" + tc + ")" + i, to);
            }
            return new E("(" + tc + ")" + paren(v.c), to);
        }
        if (v.t.kind == JT.NULL) return new E(cpp(to, x.t) + "()", to);
        if (to.kind == JT.ARRAY) {
            if (v.t.kind == JT.ARRAY && sameJT(v.t, to, x.t)) return v;
            if (!v.t.isObject()) throw fail("array cast from " + cpp(v.t, x.t), ce);
            return new E(cpp(to, x.t) + "::fromObject(" + v.c + ")", to);
        }
        if (to.rt4() != null) {
            x.include(to.rt4());
            if (v.t.rt4() != null && isSubclass(v.t.rt4(), to.rt4())) {
                if (v.isThis) return new E(cpp(to, x.t) + "(" + v.c + ")", to);
                return new E(v.c, to);   // upcast: implicit
            }
            if (v.t.kind == JT.ARRAY) throw fail("array to class cast", ce);
            return new E("jvm::jcast<" + to.rt4().cppName + ">(" + (v.isThis ? cpp(v.t, x.t) + "(this)" : v.c) + ")", to);
        }
        if (to.isObject()) {
            if (v.t.kind == JT.ARRAY) return new E(v.c + ".toObject()", to);
            return new E(v.isThis ? "jvm::Ref<jvm::JObject>(this)" : v.c, to);
        }
        if (to.ext() != null && !to.ext().matches("java[.]lang[.](Integer|Boolean|Long|Byte|Short|Character|Float|Double|Number)") && !JDK_MAP.containsKey(to.ext()) && (v.t.isObject() || v.t.ext() != null)) {
            if (v.t.ext() != null && v.t.ext().equals(to.ext())) return v;
            return new E("jvm::jcast<" + extCpp(to.ext()) + ">(" + v.c + ")", to);
        }
        throw fail("cast to " + ce.getType(), ce);
    }

    // ---- operators -------------------------------------------------------------

    static E conditional(ConditionalExpr ce, Tx x) {
        String c = cond(ce.getCondition(), x);
        E a = expr(ce.getThenExpr(), x), b = expr(ce.getElseExpr(), x);
        JT t;
        if (a.t.isPrim() && b.t.isPrim()) {
            if (a.t.isBool() && b.t.isBool()) t = JT.BOOL;
            else if (a.t.isNumeric() && b.t.isNumeric()) {
                if (a.t.prim.equals(b.t.prim)) t = a.t;
                else {
                    // Java: a constant int fitting the other (byte/short/char) operand's type keeps that type
                    Object ca = constValue(ce.getThenExpr(), x), cb = constValue(ce.getElseExpr(), x);
                    if (a.t.is("int") && fitsNarrow(ca, b.t)) t = b.t;
                    else if (b.t.is("int") && fitsNarrow(cb, a.t)) t = a.t;
                    else if ((a.t.is("byte") && b.t.is("short")) || (a.t.is("short") && b.t.is("byte"))) t = JT.prim("short");
                    else t = binaryPromote(a.t, b.t);
                }
            } else throw fail("conditional of mixed kinds", ce);
            String tc = cpp(t, x.t);
            String ac = a.t.prim.equals(t.prim) ? a.c : "(" + tc + ")" + paren(a.c);
            String bc = b.t.prim.equals(t.prim) ? b.c : "(" + tc + ")" + paren(b.c);
            return new E(c + " ? " + ac + " : " + bc, t);
        }
        if (a.t.isPrim() || b.t.isPrim()) throw fail("conditional boxing", ce);
        if (a.t.kind == JT.NULL && b.t.kind == JT.NULL) return new E(c + " ? nullptr : nullptr", JT.NUL);
        if (a.t.kind == JT.NULL) t = b.t;
        else if (b.t.kind == JT.NULL) t = a.t;
        else if (sameJT(a.t, b.t, x.t)) t = a.t;
        else if (a.t.rt4() != null && b.t.rt4() != null && isSubclass(a.t.rt4(), b.t.rt4())) t = b.t;
        else if (a.t.rt4() != null && b.t.rt4() != null && isSubclass(b.t.rt4(), a.t.rt4())) t = a.t;
        else if (a.t.rt4() != null && b.t.rt4() != null && commonSuperclass(a.t.rt4(), b.t.rt4()) != null)
            t = JT.cls(Ref.ofRt4(commonSuperclass(a.t.rt4(), b.t.rt4())));   // JLS 15.25: lub of the two classes
        else throw fail("conditional of unrelated reference types", ce);
        if (t.isString() && (a.t.kind == JT.NULL || b.t.kind == JT.NULL)) throw fail("null String", ce);
        String tc = cpp(t, x.t);
        String ac = a.t.kind == JT.NULL ? tc + "()" : sameJT(a.t, t, x.t) && !a.isThis ? a.c : tc + "(" + a.c + ")";
        String bc = b.t.kind == JT.NULL ? tc + "()" : sameJT(b.t, t, x.t) && !b.isThis ? b.c : tc + "(" + b.c + ")";
        return new E(c + " ? " + ac + " : " + bc, t);
    }

    // The nearest rt4 superclass of a that b also extends (null if they share none below Object).
    static TypeInfo commonSuperclass(TypeInfo a, TypeInfo b) {
        for (TypeInfo c = a.superType(); c != null; c = c.superType())
            if (isSubclass(b, c)) return c;
        return null;
    }

    // JLS 15.25: an int constant representable in the other operand's byte/short/char type
    static boolean fitsNarrow(Object c, JT t) {
        if (!(c instanceof Integer)) return false;
        int v = (Integer) c;
        if (t.is("byte")) return v >= Byte.MIN_VALUE && v <= Byte.MAX_VALUE;
        if (t.is("short")) return v >= Short.MIN_VALUE && v <= Short.MAX_VALUE;
        if (t.is("char")) return v >= 0 && v <= 0xFFFF;
        return false;
    }

    static boolean isDivisorSafe(Expression d, Tx x) {
        Object v = constValue(d, x);
        if (!(v instanceof Number) && !(v instanceof Character)) return false;
        long n = v instanceof Character ? (long) (Character) v : ((Number) v).longValue();
        return n != 0 && n != -1;
    }

    // Redundant parentheses around a different operator nested in a shift, bitwise or || operand:
    // same meaning (Java and C++ share these precedences), but what clang's -Wparentheses asks for.
    static E clarify(BinaryExpr.Operator parent, Expression child, E e) {
        if (!(child instanceof BinaryExpr) || ((BinaryExpr) child).getOperator() == parent) return e;
        switch (parent) {
            case LEFT_SHIFT: case SIGNED_RIGHT_SHIFT: case BINARY_AND: case BINARY_OR: case XOR: case OR:
                E r = new E("(" + e.c + ")", e.t);
                return r;
            default:
                return e;
        }
    }

    static E binary(BinaryExpr be, Tx x) {
        BinaryExpr.Operator op = be.getOperator();
        E l = expr(be.getLeft(), x), r = expr(be.getRight(), x);
        if (l.t == null || r.t == null) throw fail("type name as operand", be);
        if (op == BinaryExpr.Operator.AND || op == BinaryExpr.Operator.OR) return binaryCore(be, l, r, x);   // sequenced in C++ too
        Seq seq = new Seq(x, Arrays.asList(be.getLeft(), be.getRight()));
        return seq.wrap(binaryCore(be, seq.take(0, l), seq.take(1, r), x));
    }

    static E binaryCore(BinaryExpr be, E l, E r, Tx x) {
        BinaryExpr.Operator op = be.getOperator();
        l = clarify(op, be.getLeft(), l);
        r = clarify(op, be.getRight(), r);
        switch (op) {
            case OR: case AND:
                if (!l.t.isBool() || !r.t.isBool()) throw fail("logical op on non-boolean", be);
                return new E(l.c + " " + op.asString() + " " + r.c, JT.BOOL);
            case PLUS:
                if (l.t.isString() || r.t.isString()) return new E(strPart(l, x) + " + " + strPart(r, x), JT.string());
                break;
            default:
                break;
        }
        switch (op) {
            case EQUALS: case NOT_EQUALS: {
                String o = op.asString();
                if (l.t.isPrim() && r.t.isPrim()) return new E(l.c + " " + o + " " + r.c, JT.BOOL);
                if (l.t.isPrim() || r.t.isPrim()) throw fail("boxed comparison", be);
                if (l.t.isString() || r.t.isString()) throw fail("String identity comparison", be);
                if (l.t.kind == JT.NULL || r.t.kind == JT.NULL) {
                    if (l.isThis || r.isThis) return new E(op == BinaryExpr.Operator.EQUALS ? "false" : "true", JT.BOOL);
                    return new E(l.c + " " + o + " " + r.c, JT.BOOL);
                }
                if (l.t.kind == JT.ARRAY && r.t.kind == JT.ARRAY && sameJT(l.t, r.t, x.t)) return new E(l.c + " " + o + " " + r.c, JT.BOOL);
                if (l.t.kind == JT.ARRAY || r.t.kind == JT.ARRAY) throw fail("array/object identity comparison", be);
                if (!l.isThis && !r.isThis && sameJT(l.t, r.t, x.t)) return new E(l.c + " " + o + " " + r.c, JT.BOOL);
                String lc = l.isThis ? "this" : l.c + ".get()", rc = r.isThis ? "this" : r.c + ".get()";
                return new E("static_cast<const jvm::JObject*>(" + lc + ") " + o + " static_cast<const jvm::JObject*>(" + rc + ")", JT.BOOL);
            }
            default:
                break;
        }
        if (!l.t.isPrim() || !r.t.isPrim()) throw fail("operator " + op.asString() + " on references", be);
        switch (op) {
            case BINARY_AND: case BINARY_OR: case XOR:
                if (l.t.isBool() && r.t.isBool()) return new E(l.c + " " + op.asString() + " " + r.c, JT.BOOL);
                if (!l.t.isIntegral() || !r.t.isIntegral()) throw fail("bitwise op types", be);
                return new E(l.c + " " + op.asString() + " " + r.c, binaryPromote(l.t, r.t));
            case LESS: case GREATER: case LESS_EQUALS: case GREATER_EQUALS:
                if (!l.t.isNumeric() || !r.t.isNumeric()) throw fail("comparison types", be);
                return new E(l.c + " " + op.asString() + " " + r.c, JT.BOOL);
            case PLUS: case MINUS: case MULTIPLY:
                if (!l.t.isNumeric() || !r.t.isNumeric()) throw fail("arithmetic types", be);
                return arith(l, op.asString(), r, binaryPromote(l.t, r.t), x);
            case DIVIDE: case REMAINDER: {
                if (!l.t.isNumeric() || !r.t.isNumeric()) throw fail("arithmetic types", be);
                JT t = binaryPromote(l.t, r.t);
                if (t.isFloating()) {
                    if (op == BinaryExpr.Operator.REMAINDER) { x.sysInclude("<cmath>"); return new E("std::fmod(" + l.c + ", " + r.c + ")", t); }
                    return arith(l, "/", r, t, x);
                }
                if (isDivisorSafe(be.getRight(), x)) return new E(l.c + " " + op.asString() + " " + r.c, t);
                String f = (t.is("long") ? "jvm::l" : "jvm::i") + (op == BinaryExpr.Operator.DIVIDE ? "div" : "rem");
                return new E(f + "(" + l.c + ", " + r.c + ")", t);
            }
            case LEFT_SHIFT: case SIGNED_RIGHT_SHIFT: case UNSIGNED_RIGHT_SHIFT: {
                if (!l.t.isIntegral() || !r.t.isIntegral()) throw fail("shift types", be);
                return shift(l, op, r, be.getRight(), x);
            }
            default:
                throw fail("operator " + op, be);
        }
    }

    // Arithmetic in the promoted type. C++ arithmetic on int8/uint16/int16 also promotes to int;
    // int with long promotes to int64 in both. float+int is float in both.
    static E arith(E l, String op, E r, JT t, Tx x) {
        return new E(l.c + " " + op + " " + r.c, t);
    }

    static E shift(E l, BinaryExpr.Operator op, E r, Expression rightExpr, Tx x) {
        JT t = unaryPromote(l.t);
        boolean lng = t.is("long");
        Object cv = constValue(rightExpr, x);
        String fn;
        switch (op) {
            case LEFT_SHIFT: fn = lng ? "lshl" : "ishl"; break;
            case SIGNED_RIGHT_SHIFT: fn = lng ? "lshr" : "ishr"; break;
            default: fn = lng ? "lushr" : "iushr"; break;
        }
        if (cv != null && op != BinaryExpr.Operator.UNSIGNED_RIGHT_SHIFT) {
            long n = cv instanceof Character ? (long) (Character) cv : ((Number) cv).longValue();
            n &= lng ? 63 : 31;
            return new E(l.c + " " + op.asString() + " " + n, t);
        }
        String rc = r.t.is("long") ? "(jint)" + paren(r.c) : r.c;
        return new E("jvm::" + fn + "(" + l.c + ", " + rc + ")", t);
    }

    // one operand of a string concatenation
    static String strPart(E e, Tx x) {
        if (e.t.isString()) return e.c;
        if (e.t.isPrim()) return "jvm::str(" + e.c + ")";
        throw new Untranslatable("string concatenation of a reference");
    }

    static E unary(UnaryExpr ue, Tx x) {
        E v = expr(ue.getExpression(), x);
        UnaryExpr.Operator op = ue.getOperator();
        switch (op) {
            case LOGICAL_COMPLEMENT:
                if (!v.t.isBool()) throw fail("! on non-boolean", ue);
                return new E("!" + paren(v.c), JT.BOOL);
            case MINUS: {
                Expression in = ue.getExpression();
                if (in instanceof IntegerLiteralExpr) return new E(intLit(-((IntegerLiteralExpr) in).asNumber().intValue()), JT.INT);
                if (in instanceof LongLiteralExpr) return new E(longLit(-((LongLiteralExpr) in).asNumber().longValue()), JT.LONG);
                if (!v.t.isNumeric()) throw fail("- on non-number", ue);
                return new E("-" + paren(v.c), unaryPromote(v.t));
            }
            case PLUS:
                if (!v.t.isNumeric()) throw fail("+ on non-number", ue);
                return new E("+" + paren(v.c), unaryPromote(v.t));
            case BITWISE_COMPLEMENT:
                if (!v.t.isIntegral()) throw fail("~ on non-integral", ue);
                return new E("~" + paren(v.c), unaryPromote(v.t));
            case PREFIX_INCREMENT: case PREFIX_DECREMENT:
                if (!v.t.isNumeric()) throw fail("++/-- type", ue);
                if (v.t.isBool()) throw fail("++ on boolean", ue);
                return new E(op.asString() + v.c, v.t);
            case POSTFIX_INCREMENT: case POSTFIX_DECREMENT:
                if (!v.t.isNumeric()) throw fail("++/-- type", ue);
                return new E(v.c + op.asString(), v.t);
        }
        throw fail("unary " + op, ue);
    }

    // a target whose C++ text can be evaluated twice without changing behaviour
    static boolean pureTarget(Expression e, Tx x) {
        if (e instanceof NameExpr) return true;
        if (e instanceof FieldAccessExpr) return pureScope(((FieldAccessExpr) e).getScope());
        if (e instanceof ArrayAccessExpr) return pureScope(((ArrayAccessExpr) e).getName()) && pureScope(((ArrayAccessExpr) e).getIndex());
        return false;
    }

    static boolean pureScope(Expression e) {
        if (e instanceof NameExpr || e instanceof ThisExpr || e instanceof LiteralExpr) return true;
        if (e instanceof FieldAccessExpr) return pureScope(((FieldAccessExpr) e).getScope());
        if (e instanceof ArrayAccessExpr) return pureScope(((ArrayAccessExpr) e).getName()) && pureScope(((ArrayAccessExpr) e).getIndex());
        if (e instanceof EnclosedExpr) return pureScope(((EnclosedExpr) e).getInner());
        if (e instanceof BinaryExpr) return pureScope(((BinaryExpr) e).getLeft()) && pureScope(((BinaryExpr) e).getRight());
        if (e instanceof UnaryExpr) {
            UnaryExpr u = (UnaryExpr) e;
            return !u.getOperator().asString().contains("++") && !u.getOperator().asString().contains("--") && pureScope(u.getExpression());
        }
        return false;
    }

    static E assign(AssignExpr ae, Tx x) {
        Expression te = ae.getTarget();
        while (te instanceof EnclosedExpr) te = ((EnclosedExpr) te).getInner();
        // Java evaluates the target's array and index (or object) before the value
        List<Expression> ops = new ArrayList<>();
        if (te instanceof ArrayAccessExpr) { ops.add(((ArrayAccessExpr) te).getName()); ops.add(((ArrayAccessExpr) te).getIndex()); }
        else if (te instanceof FieldAccessExpr) ops.add(((FieldAccessExpr) te).getScope());
        else if (ae.getOperator() != AssignExpr.Operator.ASSIGN) ops.add(te);
        ops.add(ae.getValue());
        Seq seq = new Seq(x, ops);
        if (!seq.any()) return assignCore(ae, te, expr(te, x), x);
        if (!(te instanceof ArrayAccessExpr)) throw fail("assignment whose value changes its target", ae);
        ArrayAccessExpr aa = (ArrayAccessExpr) te;
        E a = seq.take(0, expr(aa.getName(), x));
        E i = seq.take(1, expr(aa.getIndex(), x));
        if (a.t == null || a.t.kind != JT.ARRAY) throw fail("indexing a non-array", aa);
        // the value is evaluated last, inside assignCore, after the captured array and index
        return seq.wrap(assignCore(ae, te, new E(a.c + "[" + i.c + "]", a.t.elem), x));
    }

    static E assignCore(AssignExpr ae, Expression te, E t, Tx x) {
        if (t.t == null) throw fail("assignment to a type", ae);
        AssignExpr.Operator op = ae.getOperator();
        if (op == AssignExpr.Operator.ASSIGN) {
            String v = exprTo(ae.getValue(), t.t, x);
            // hand-ported raw back-pointers (Node::previousNode, SecondaryNode::secondaryPrev; PORTING_PLAN 4.3)
            if (te instanceof FieldAccessExpr || te instanceof NameExpr) {
                String fn = te instanceof FieldAccessExpr ? ((FieldAccessExpr) te).getNameAsString() : ((NameExpr) te).getNameAsString();
                if ((fn.equals("previousNode") || fn.equals("secondaryPrev")) && !(ae.getValue() instanceof NullLiteralExpr))
                    v = "jvm::rawPtr(" + v + ")";
            }
            return new E(t.c + " = " + v, t.t);
        }
        E v = expr(ae.getValue(), x);
        if (op == AssignExpr.Operator.PLUS && t.t.isString()) return new E(t.c + " += " + strPart(v, x), t.t);
        if (!t.t.isPrim() || !v.t.isPrim()) throw fail("compound assignment on references", ae);
        BinaryExpr.Operator bop = op.toBinaryOperator().get();
        // Java: t = (T)(t op v), op evaluated in the promoted type
        if (t.t.isBool()) {
            if (bop == BinaryExpr.Operator.BINARY_AND || bop == BinaryExpr.Operator.BINARY_OR || bop == BinaryExpr.Operator.XOR)
                return new E(t.c + " " + op.asString() + " " + v.c, t.t);
            throw fail("compound op on boolean", ae);
        }
        JT pt;
        boolean shiftOp = bop == BinaryExpr.Operator.LEFT_SHIFT || bop == BinaryExpr.Operator.SIGNED_RIGHT_SHIFT || bop == BinaryExpr.Operator.UNSIGNED_RIGHT_SHIFT;
        pt = shiftOp ? unaryPromote(t.t) : binaryPromote(t.t, v.t);
        boolean simple;
        switch (bop) {
            case PLUS: case MINUS: case MULTIPLY: case BINARY_AND: case BINARY_OR: case XOR:
                simple = !(pt.isFloating() && t.t.isIntegral());
                break;
            case DIVIDE: case REMAINDER:
                simple = pt.isFloating() ? (bop == BinaryExpr.Operator.DIVIDE && !t.t.isIntegral()) : isDivisorSafe(ae.getValue(), x);
                break;
            case LEFT_SHIFT: case SIGNED_RIGHT_SHIFT: {
                Object cv = constValue(ae.getValue(), x);
                if (cv instanceof Number && !v.t.is("long")) {
                    long n = ((Number) cv).longValue() & (pt.is("long") ? 63 : 31);
                    return new E(t.c + " " + op.asString() + " " + n, t.t);
                }
                simple = false;
                break;
            }
            default:
                simple = false;
        }
        if (simple) return new E(t.c + " " + op.asString() + " " + v.c, t.t);
        if (!pureTarget(te, x)) throw fail("compound assignment needing expansion on an impure target", ae);
        E lhs = new E(t.c, t.t);
        E res = binaryOn(lhs, v, bop, ae.getValue(), x, ae);
        String val = res.c;
        if (!res.t.prim.equals(t.t.prim)) {
            if (res.t.isFloating() && t.t.isIntegral()) {
                String f = res.t.is("float") ? "f" : "d";
                val = t.t.is("long") ? "jvm::" + f + "2l(" + val + ")" : "(" + cpp(t.t, x.t) + ")jvm::" + f + "2i(" + val + ")";
            } else val = "(" + cpp(t.t, x.t) + ")" + paren(val);
        }
        return new E(t.c + " = " + val, t.t);
    }

    // binary op on already-translated operands (for expanded compound assignments)
    static E binaryOn(E l, E r, BinaryExpr.Operator op, Expression rightExpr, Tx x, Node n) {
        switch (op) {
            case PLUS: case MINUS: case MULTIPLY: case BINARY_AND: case BINARY_OR: case XOR:
                return new E(paren(l.c) + " " + op.asString() + " " + paren(r.c), binaryPromote(l.t, r.t));
            case DIVIDE: case REMAINDER: {
                JT t = binaryPromote(l.t, r.t);
                if (t.isFloating()) {
                    if (op == BinaryExpr.Operator.REMAINDER) { x.sysInclude("<cmath>"); return new E("std::fmod(" + l.c + ", " + r.c + ")", t); }
                    return new E(paren(l.c) + " / " + paren(r.c), t);
                }
                if (isDivisorSafe(rightExpr, x)) return new E(paren(l.c) + " " + op.asString() + " " + paren(r.c), t);
                String f = (t.is("long") ? "jvm::l" : "jvm::i") + (op == BinaryExpr.Operator.DIVIDE ? "div" : "rem");
                return new E(f + "(" + l.c + ", " + r.c + ")", t);
            }
            case LEFT_SHIFT: case SIGNED_RIGHT_SHIFT: case UNSIGNED_RIGHT_SHIFT:
                return shift(l, op, r, rightExpr, x);
            default:
                throw fail("compound operator " + op, n);
        }
    }

    // ======================================================================
    // Emission
    // ======================================================================

    static String annotationSingle(ClassOrInterfaceDeclaration d, String name) {
        return d.getAnnotationByName(name).map(a -> {
            if (a instanceof SingleMemberAnnotationExpr) {
                Expression v = ((SingleMemberAnnotationExpr) a).getMemberValue();
                return v instanceof StringLiteralExpr ? ((StringLiteralExpr) v).asString() : v.toString();
            }
            return null;
        }).orElse(null);
    }

    static String originalMember(com.github.javaparser.ast.nodeTypes.NodeWithAnnotations<?> n) {
        Optional<AnnotationExpr> a = n.getAnnotationByName("OriginalMember");
        if (!a.isPresent() || !(a.get() instanceof NormalAnnotationExpr)) return null;
        String owner = "", name = "", desc = "";
        for (MemberValuePair p : ((NormalAnnotationExpr) a.get()).getPairs()) {
            String v = p.getValue() instanceof StringLiteralExpr ? ((StringLiteralExpr) p.getValue()).asString() : p.getValue().toString();
            switch (p.getNameAsString()) {
                case "owner": owner = v; break;
                case "name": name = v; break;
                case "descriptor": desc = v; break;
            }
        }
        return owner + "." + name + " " + desc;
    }

    static String guard(TypeInfo t) { return "RT4_" + t.simpleName.toUpperCase(Locale.ROOT) + "_H"; }

    static String emitHeader(TypeInfo t) {
        StringBuilder b = new StringBuilder();
        b.append("// rt4/").append(t.simpleName).append(".java -> C++11. Generated by tools/java2cpp; when porting, change this line to say Hand-ported.\n");
        b.append("#ifndef ").append(guard(t)).append("\n#define ").append(guard(t)).append("\n\n");
        b.append("#include \"jvm/jvm.h\"\n");

        Set<TypeInfo> fwd = new TreeSet<>(Comparator.comparing(x -> x.javaName));
        Set<String> includes = new TreeSet<>();
        boolean ext = collectSignatureTypes(t, fwd);
        if (t.superRef != null) {
            if (t.superRef.rt4 != null) includes.add(t.superRef.rt4.fileBase);
            else ext = true;
        }
        for (Ref r : t.interfaces) {
            if (r.rt4 != null) includes.add(r.rt4.fileBase);
            else ext = true;
        }
        if (ext) b.append("#include \"rt4/gen/JavaExternals.h\"\n");
        for (String inc : includes) if (!inc.equals(t.fileBase)) b.append("#include \"rt4/").append(inc).append(".h\"\n");
        b.append("\nnamespace rt4 {\n\n");
        Set<String> fwdNames = new TreeSet<>();
        for (TypeInfo f : fwd) {
            if (f.fileBase.equals(t.fileBase) || includes.contains(f.fileBase)) continue;
            if (f.outer != null) { fwdNames.add("// needs " + f.javaName + ": included via rt4/" + f.fileBase + ".h in the .cpp"); continue; }
            fwdNames.add("class " + f.simpleName + ";");
        }
        for (String s : fwdNames) b.append(s).append('\n');
        if (!fwdNames.isEmpty()) b.append('\n');
        emitClass(b, t, "");
        b.append("\n} // namespace rt4\n\n#endif\n");
        return b.toString();
    }

    // returns whether externals are used
    static boolean collectSignatureTypes(TypeInfo t, Set<TypeInfo> fwd) {
        boolean ext = false;
        for (FieldInfo f : t.fields) { rt4TypesIn(f.type, t, fwd); ext |= usesExternals(f.type, t); }
        for (MethodInfo m : t.methods) {
            rt4TypesIn(m.decl.getType(), t, fwd);
            ext |= usesExternals(m.decl.getType(), t);
            for (Parameter p : m.decl.getParameters()) { rt4TypesIn(p.getType(), t, fwd); ext |= usesExternals(p.getType(), t); }
        }
        for (CtorInfo c : t.ctors) if (c.decl != null)
            for (Parameter p : c.decl.getParameters()) { rt4TypesIn(p.getType(), t, fwd); ext |= usesExternals(p.getType(), t); }
        for (TypeInfo n : t.nested) ext |= collectSignatureTypes(n, fwd);
        return ext;
    }

    static String baseList(TypeInfo t) {
        List<String> bases = new ArrayList<>();
        if (t.superRef != null) bases.add("public " + (t.superRef.rt4 != null ? t.superRef.rt4.cppName : extCpp(t.superRef.ext)));
        for (Ref r : t.interfaces) bases.add("public " + (r.rt4 != null ? r.rt4.cppName : extCpp(r.ext)));
        if (bases.isEmpty()) bases.add(t.virtualJObject ? "public virtual jvm::JObject" : "public jvm::JObject");
        return " : " + String.join(", ", bases);
    }

    static void emitClass(StringBuilder b, TypeInfo t, String ind) {
        if (t.originalClass != null) b.append(ind).append("// ").append(t.originalClass).append('\n');
        String kw = t.isInterface ? "interface" : t.isAbstract ? "abstract class" : "class";
        b.append(ind).append("class ").append(t.simpleName).append(baseList(t)).append(" {  // Java ").append(kw).append('\n');
        b.append(ind).append("public:\n");
        String in = ind + "    ";

        for (TypeInfo n : t.nested) { emitClass(b, n, in); b.append('\n'); }

        // fields
        boolean any = false;
        for (FieldInfo f : t.fields) {
            any = true;
            String ty = fieldCppType(f);
            boolean constexprField = f.isStatic && f.isFinal && f.constEvaluated && f.constValue != null && f.type instanceof PrimitiveType;
            b.append(in);
            if (constexprField) {
                b.append("static constexpr ").append(ty).append(' ').append(f.cppName).append(" = ").append(f.memberInit).append(';');
            } else if (f.isStatic) {
                b.append("static ").append(ty).append(' ').append(f.cppName).append(';');
            } else {
                b.append(ty).append(' ').append(f.cppName);
                boolean atomic = f.isVolatile && f.type instanceof PrimitiveType;
                if (f.memberInit != null) b.append(atomic ? "{" + f.memberInit + "}" : " = " + f.memberInit);
                else if (f.type instanceof PrimitiveType) b.append(atomic ? "{" + zero(f.type) + "}" : "{}");
                b.append(';');
            }
            b.append(memberComment(f.original, f.isVolatile && !(f.type instanceof PrimitiveType) ? "volatile in Java" : f.pending ? "initializer not ported" : null)).append('\n');
        }
        if (any) b.append('\n');

        // constructors
        if (!t.isInterface) {
            for (CtorInfo c : t.ctors) {
                b.append(in);
                if (c.paramTypes.size() == 1) b.append("explicit ");
                b.append(t.simpleName).append('(').append(params(c.paramTypes, c.paramNames)).append(");")
                        .append(memberComment(c.original, null)).append('\n');
            }
            if (t.needsUninit) b.append(in).append("explicit ").append(t.simpleName).append("(jvm::Uninit);\n");
        }
        b.append(in).append("virtual ~").append(t.simpleName).append("();\n\n");

        // methods
        Set<String> usings = new TreeSet<>();
        if (t.superType() != null) {
            List<TypeInfo> anc = new ArrayList<>();
            for (TypeInfo a = t.superType(); a != null; a = a.superType()) anc.add(a);
            for (MethodInfo m : t.methods)
                for (TypeInfo a : anc)
                    for (MethodInfo am : a.methods)
                        if (am.cppName.equals(m.cppName) && !am.isPrivate && !am.paramTypes.equals(m.paramTypes))
                            usings.add(m.cppName);
        }
        for (String u : usings) b.append(in).append("using ").append(t.superType().cppName).append("::").append(u).append(";\n");
        for (MethodInfo m : t.methods) {
            b.append(in);
            if (m.isStatic) b.append("static ");
            else if (m.isVirtual) b.append("virtual ");
            b.append(m.returnType).append(' ').append(m.cppName).append('(').append(params(m.paramTypes, m.paramNames)).append(')');
            if (m.isOverride) b.append(" override");
            if (m.isAbstract) b.append(" = 0");
            b.append(';');
            List<String> notes = new ArrayList<>();
            if (m.isSync) notes.add("synchronized");
            if (m.coveriantNote != null) notes.add(m.coveriantNote);
            if (!m.cppName.equals(m.javaName)) notes.add("Java name: " + m.javaName);
            b.append(memberComment(m.original, notes.isEmpty() ? null : String.join("; ", notes))).append('\n');
        }
        if (needsClinit(t)) b.append('\n').append(in).append("static void clinit();\n");
        if (t.hasSyncInstance) b.append(in).append("jvm::Monitor monitor;       // synchronized methods\n");
        if (t.hasSyncStatic) b.append(in).append("static jvm::Monitor classMonitor;  // static synchronized methods\n");
        b.append(ind).append("};\n");
    }

    static String zero(Type t) {
        return ((PrimitiveType) t).getType() == PrimitiveType.Primitive.BOOLEAN ? "false" : "0";
    }

    static String fieldCppType(FieldInfo f) {
        String ty = cppType(f.type, f.owner);
        if (f.isVolatile && f.type instanceof PrimitiveType) ty = "std::atomic<" + ty + ">";
        return ty;
    }

    static String memberComment(String original, String extra) {
        StringBuilder s = new StringBuilder();
        if (original != null) s.append(original);
        if (extra != null) { if (s.length() > 0) s.append("; "); s.append(extra); }
        return s.length() == 0 ? "" : "  // " + s;
    }

    static String params(List<String> types, List<String> names) {
        List<String> ps = new ArrayList<>();
        for (int i = 0; i < types.size(); i++) ps.add(types.get(i) + " " + names.get(i));
        return String.join(", ", ps);
    }

    static boolean needsClinit(TypeInfo t) {
        for (Node n : t.staticInitOrder) {
            if (n instanceof InitializerDeclaration) return true;
            FieldInfo f = fieldForVar(t, (VariableDeclarator) n);
            if (f.clinitExpr != null || f.pending) return true;
        }
        return false;
    }

    static FieldInfo fieldForVar(TypeInfo t, VariableDeclarator v) {
        for (FieldInfo f : t.fields) if (f.var == v) return f;
        throw new IllegalStateException();
    }

    static void allTypes(TypeInfo t, List<TypeInfo> out) {
        out.add(t);
        for (TypeInfo n : t.nested) allTypes(n, out);
    }

    static String emitSource(TypeInfo top) {
        StringBuilder b = new StringBuilder();
        if (translating(top))
            b.append("// rt4/").append(top.simpleName).append(".java -> C++11. ").append(TRANSLATED_MARK).append("; review, then change this line to say Hand-ported.\n");
        else
            b.append("// rt4/").append(top.simpleName).append(".java -> C++11. Generated by tools/java2cpp; when porting, change this line to say Hand-ported.\n");
        b.append("#include \"rt4/").append(top.simpleName).append(".h\"\n\n");
        Set<String> sys = new TreeSet<>();
        for (String h : extraIncludes.getOrDefault(top, Collections.<String>emptySet())) if (h.startsWith("<")) sys.add(h);
        for (String h : sys) b.append("#include ").append(h).append('\n');
        if (!sys.isEmpty()) b.append('\n');
        // include every rt4 type the Java file mentions, so ported bodies have what they need
        Set<String> inc = new TreeSet<>();
        for (ClassOrInterfaceType ct : top.decl.findAll(ClassOrInterfaceType.class)) {
            if (ct.getParentNode().isPresent() && ct.getParentNode().get() instanceof ClassOrInterfaceType) continue;
            Ref r = resolve(ct, top);
            if (r.rt4 != null) inc.add(r.rt4.fileBase);
        }
        for (NameExpr ne : top.decl.findAll(NameExpr.class)) {
            String n = ne.getNameAsString();
            if (visibleTop(n, top.file) && !top.file.singleImports.containsKey(n)) inc.add(n);
        }
        for (FieldAccessExpr fa : top.decl.findAll(FieldAccessExpr.class)) {
            String s = fa.getScope().toString();
            if (visibleTop(s, top.file) && !top.file.singleImports.containsKey(s)) inc.add(s);
        }
        for (MethodCallExpr mc : top.decl.findAll(MethodCallExpr.class)) {
            if (mc.getScope().isPresent()) {
                String s = mc.getScope().get().toString();
                if (visibleTop(s, top.file) && !top.file.singleImports.containsKey(s)) inc.add(s);
            }
        }
        for (String h : extraIncludes.getOrDefault(top, Collections.<String>emptySet()))
            if (h.startsWith("rt4/")) inc.add(h.substring(4, h.length() - 2));
        inc.remove(top.simpleName);
        for (String s : inc) b.append("#include \"rt4/").append(s).append(".h\"\n");
        b.append("#include \"rt4/gen/JavaExternals.h\"\n\nnamespace rt4 {\n");
        b.append("\nusing jvm::JArray;\nusing jvm::Ref;\nusing jvm::jnew;\n");
        List<TypeInfo> all = new ArrayList<>();
        allTypes(top, all);
        for (TypeInfo t : all) emitDefinitions(b, t);
        b.append("\n} // namespace rt4\n");
        return b.toString();
    }

    static void emitDefinitions(StringBuilder b, TypeInfo t) {
        String q = t.cppName;
        b.append("\n// ---- ").append(t.javaName).append(" ").append(repeat('-', Math.max(4, 70 - t.javaName.length()))).append("\n\n");

        // static fields
        boolean any = false;
        for (FieldInfo f : t.fields) {
            if (!f.isStatic) continue;
            String ty = fieldCppType(f);
            boolean constexprField = f.isFinal && f.constEvaluated && f.constValue != null && f.type instanceof PrimitiveType;
            if (constexprField) {
                b.append("constexpr ").append(ty).append(' ').append(q).append("::").append(f.cppName).append(";\n");
            } else {
                b.append(ty).append(' ').append(q).append("::").append(f.cppName);
                if (f.memberInit != null) {
                    b.append(f.isVolatile && f.type instanceof PrimitiveType ? "(" + f.memberInit + ")" : " = " + f.memberInit);
                } else if (f.isVolatile && f.type instanceof PrimitiveType) {
                    b.append('(').append(zero(f.type)).append(')');
                }
                b.append(";\n");
            }
            any = true;
        }
        if (t.hasSyncStatic) { b.append("jvm::Monitor ").append(q).append("::classMonitor;\n"); any = true; }
        if (any) b.append('\n');

        // constructors / destructor
        if (!t.isInterface) {
            for (CtorInfo c : t.ctors) emitCtor(b, t, c);
            if (t.needsUninit) {
                b.append(q).append("::").append(t.simpleName).append("(jvm::Uninit u)");
                TypeInfo base = t.superType();
                if (base != null && !hasCppDefaultCtor(base)) b.append(" : ").append(base.simpleName).append("(u)");
                b.append(" {\n    (void)u;\n}\n\n");
            }
        }
        // A class that declares finalize() runs it from its destructor: the last Ref dropping is
        // when Java's collector would have found the object unreachable.
        boolean finalizes = false;
        for (MethodInfo m : t.methods) {
            if (m.javaName.equals("finalize") && m.paramTypes.isEmpty() && !m.isStatic && !m.isAbstract) finalizes = true;
        }
        b.append(q).append("::~").append(t.simpleName).append("() {\n");
        if (finalizes) b.append("    ").append(t.simpleName).append("::finalize();   // Java ran finalize() when the object became unreachable\n");
        b.append("}\n\n");

        for (MethodInfo m : t.methods) {
            if (m.isAbstract) continue;
            b.append(memberDoc(m.original));
            b.append(m.returnType).append(' ').append(q).append("::").append(m.cppName).append('(')
                    .append(params(m.paramTypes, m.paramNames)).append(") {\n");
            if (m.txBody != null) {
                b.append(m.txBody);
            } else if (m.autoBody != null) {
                if (!m.autoBody.isEmpty()) b.append("    ").append(m.autoBody).append('\n');
            } else {
                String sig = t.javaName + "." + m.javaName + "(" + m.decl.getParameters().stream().map(p -> p.getType().asString()).collect(Collectors.joining(", ")) + ")";
                if (m.isSync) b.append("    // synchronized: ").append(m.isStatic ? "JSYNCHRONIZED(classMonitor);" : "JSYNCHRONIZED(monitor);").append('\n');
                b.append("    RT4_NOT_PORTED(\"").append(sig).append("\");\n");
                if (m.isNative) b.append("    // native method\n");
                else if (m.decl.getBody().isPresent()) b.append(javaComment(t, m.decl.getBody().get()));
            }
            b.append("}\n\n");
        }

        if (needsClinit(t)) emitClinit(b, t);
    }

    static void emitCtor(StringBuilder b, TypeInfo t, CtorInfo c) {
        String q = t.cppName;
        b.append(memberDoc(c.original));
        b.append(q).append("::").append(t.simpleName).append('(').append(params(c.paramTypes, c.paramNames)).append(')');
        TypeInfo base = t.superType();
        StringBuilder fieldInits = new StringBuilder();
        for (FieldInfo f : t.fields)
            if (!f.isStatic && f.ctorInit != null)
                fieldInits.append("    this->").append(f.cppName).append(" = ").append(f.ctorInit).append(";  // field initializer\n");
        boolean delegating = c.decl != null && !c.decl.getBody().getStatements().isEmpty()
                && c.decl.getBody().getStatements().get(0) instanceof ExplicitConstructorInvocationStmt
                && ((ExplicitConstructorInvocationStmt) c.decl.getBody().getStatements().get(0)).isThis();
        if (delegating) fieldInits.setLength(0);   // this(...) runs them in the target constructor
        if (c.txBody != null) fieldInits.setLength(0);   // translateCtor wrote them all, in declaration order
        if (c.autoBody != null) {
            if (c.autoInit != null) b.append(" : ").append(c.autoInit);
            b.append(" {\n");
            if (c.txBody != null && c.txBody.startsWith("    jvm::CtorGuard")) {
                int nl = c.txBody.indexOf('\n') + 1;
                b.append(c.txBody, 0, nl).append(fieldInits).append(c.txBody.substring(nl));
            } else {
                b.append(fieldInits);
                if (c.txBody != null) b.append(c.txBody);
            }
            if (!c.autoBody.isEmpty()) b.append("    ").append(c.autoBody).append('\n');
            b.append("}\n\n");
            return;
        }
        if (base != null && !hasCppDefaultCtor(base)) b.append(" : ").append(base.simpleName).append("(jvm::Uninit())");
        b.append(" {\n").append(fieldInits);
        String sig = t.javaName + ".<init>(" + (c.decl == null ? "" : c.decl.getParameters().stream().map(p -> p.getType().asString()).collect(Collectors.joining(", "))) + ")";
        b.append("    RT4_NOT_PORTED(\"").append(sig).append("\");\n");
        List<String> pending = new ArrayList<>();
        for (FieldInfo f : t.fields) if (!f.isStatic && f.pending) pending.add(f.javaName + " = " + f.init + ";");
        for (BodyDeclaration<?> m : t.decl.getMembers())
            if (m instanceof InitializerDeclaration && !((InitializerDeclaration) m).isStatic()) pending.add("{ instance initializer at line " + line(m) + " }");
        if (!pending.isEmpty()) {
            b.append("    /* Java field initializers (run after super(), before the body):\n");
            for (String p : pending) b.append("    ").append(escapeComment(p)).append('\n');
            b.append("    */\n");
        }
        if (c.decl != null) b.append(javaComment(t, c.decl.getBody()));
        b.append("}\n\n");
    }

    // --translate: the whole static initializer (field initializers and static blocks, in order)
    static String translateClinit(TypeInfo t) {
        Tx x = new Tx(t, true, false);
        x.returnType = JT.VOID_T;
        StringBuilder b = new StringBuilder();
        try {
            for (Node n : t.staticInitOrder) {
                if (n instanceof InitializerDeclaration) {
                    b.append("    {\n");
                    blockBody(((InitializerDeclaration) n).getBody(), x, b, "        ");
                    b.append("    }\n");
                    continue;
                }
                FieldInfo f = fieldForVar(t, (VariableDeclarator) n);
                if (f.clinitExpr != null) b.append("    ").append(f.cppName).append(" = ").append(f.clinitExpr).append(";\n");
                else if (f.pending) b.append("    ").append(f.cppName).append(" = ").append(exprTo(f.init, jt(f.type, t), x)).append(";\n");
            }
            stat("clinit: translated (body)");
            return b.toString();
        } catch (Untranslatable u) {
            untranslated.add(t.javaName + ".<clinit>: " + u.getMessage());
            return null;
        }
    }

    static void emitClinit(StringBuilder b, TypeInfo t) {
        b.append("// static initializers, in Java's textual order\n");
        b.append("void ").append(t.cppName).append("::clinit() {\n");
        if (translating(t)) {
            String tx = t.txClinit;
            if (tx != null) {
                b.append(tx).append("}\n\n");
                return;
            }
        }
        boolean stubbed = false;
        StringBuilder rest = new StringBuilder();
        for (Node n : t.staticInitOrder) {
            if (n instanceof InitializerDeclaration) {
                if (!stubbed) {
                    b.append("    RT4_NOT_PORTED(\"").append(t.javaName).append(".<clinit>\");\n");
                    stubbed = true;
                }
                rest.append("    static ").append(dedentText(t, ((InitializerDeclaration) n).getBody(), "    ").trim()).append('\n');
                continue;
            }
            FieldInfo f = fieldForVar(t, (VariableDeclarator) n);
            if (f.clinitExpr != null && !stubbed) {
                b.append("    ").append(f.cppName).append(" = ").append(f.clinitExpr).append(";\n");
            } else if (f.clinitExpr != null || f.pending) {
                if (!stubbed) {
                    b.append("    RT4_NOT_PORTED(\"").append(t.javaName).append(".<clinit>\");\n");
                    stubbed = true;
                }
                rest.append("    ").append(f.javaName).append(" = ").append(sourceText(t, f.init)).append(";\n");
            }
        }
        if (rest.length() > 0) b.append("    /* Java (remaining static initializers):\n").append(escapeComment(rest.toString())).append("    */\n");
        b.append("}\n\n");
        stat(stubbed ? "clinit: stub" : "clinit: translated");
    }

    static String memberDoc(String original) {
        return original == null ? "" : "// " + original + "\n";
    }

    // The original Java text of a node, dedented, inside a C comment.
    static String javaComment(TypeInfo t, Node body) {
        String text = dedentText(t, body, "    ");
        return "    /* Java:\n" + escapeComment(text) + "    */\n";
    }

    static String sourceText(TypeInfo t, Node n) {
        return dedentText(t, n, "").trim().replaceAll("\\s*\\n\\s*", " ");
    }

    static String dedentText(TypeInfo t, Node n, String indent) {
        com.github.javaparser.Range r = n.getRange().get();
        List<String> lines = t.file.lines;
        List<String> out = new ArrayList<>();
        for (int i = r.begin.line; i <= r.end.line; i++) {
            String l = lines.get(i - 1);
            if (i == r.end.line) l = l.substring(0, Math.min(l.length(), r.end.column));
            if (i == r.begin.line) l = l.substring(Math.min(l.length(), r.begin.column - 1));
            out.add(l.replace("\t", "    "));
        }
        // The first line starts mid-line (at the node), so measure indentation on the rest.
        int min = Integer.MAX_VALUE;
        for (int i = 1; i < out.size(); i++) {
            String l = out.get(i);
            if (!l.trim().isEmpty()) min = Math.min(min, l.length() - l.replaceAll("^\\s+", "").length());
        }
        if (min == Integer.MAX_VALUE) min = 0;
        StringBuilder s = new StringBuilder();
        for (int i = 0; i < out.size(); i++) {
            String l = out.get(i);
            String x = l.trim().isEmpty() ? "" : i == 0 ? l.trim() : l.substring(Math.min(min, l.length()));
            s.append(x.isEmpty() ? "" : indent + x).append('\n');
        }
        return s.toString();
    }

    // Java text going into a C comment: drop deob annotations, defuse comment delimiters and trigraphs.
    static String escapeComment(String s) {
        s = s.replaceAll("@Pc\\(\\d+\\)\\s*", "").replaceAll("@OriginalArg\\(\\d+\\)\\s*", "");
        return s.replace("*/", "*\\/").replace("/*", "/\\*").replace("??", "?\\?");
    }

    static String repeat(char c, int n) {
        StringBuilder s = new StringBuilder();
        for (int i = 0; i < n; i++) s.append(c);
        return s.toString();
    }

    static void emitExternal(String fq, Map<String, String> sup, Set<String> done, StringBuilder b) {
        if (!done.add(fq)) return;
        String base = sup.get(fq);
        if (base != null && !externals.contains(base) && !done.contains(base)) base = null;
        if (base != null) emitExternal(base, sup, done, b);
        String n = extCpp(fq).substring("jext::".length());
        String bn = base == null ? "public virtual jvm::JObject" : "public " + extCpp(base).substring("jext::".length());
        b.append("class ").append(n).append(" : ").append(bn).append(" {};  // ").append(fq).append('\n');
    }

    static String emitExternals() {
        StringBuilder b = new StringBuilder();
        b.append("// Placeholders for the JDK, JOGL and plugin types that rt4 signatures mention.\n");
        b.append("// Generated by tools/java2cpp (always overwritten). Each one is replaced as the\n");
        b.append("// platform layer (PORTING_PLAN.md section 3) takes over the code that used it.\n");
        b.append("#ifndef RT4_GEN_JAVAEXTERNALS_H\n#define RT4_GEN_JAVAEXTERNALS_H\n\n#include \"jvm/jvm.h\"\n");
        // JDK types with a real implementation in src/platform (tools/java2cpp/provided.txt)
        Set<String> provided = new TreeSet<>();
        try {
            Path pl = Paths.get(System.getProperty("java2cpp.provided", "tools/java2cpp/provided.txt"));
            if (Files.exists(pl))
                for (String l : Files.readAllLines(pl, StandardCharsets.UTF_8)) {
                    l = l.replaceAll("#.*", "").trim();
                    if (!l.isEmpty()) provided.add(l);
                }
        } catch (IOException e) { throw new UncheckedIOException(e); }
        if (!provided.isEmpty()) b.append("#include \"platform/jext.h\"  // provided: ").append(String.join(", ", provided)).append("\n");
        b.append("\nnamespace jext {\n\n");
        // JDK supertypes, so a Ref<Canvas> converts to Ref<Component> as in Java. Bases are emitted first.
        Map<String, String> sup = JDK_SUPER;
        Set<String> done = new HashSet<>(provided);
        for (String fq : externals) emitExternal(fq, sup, done, b);
        b.append("\n} // namespace jext\n\n#endif\n");
        return b.toString();
    }

    static String emitStaticInit() {
        StringBuilder b = new StringBuilder();
        b.append("// Runs every class's static initializers (PORTING_PLAN.md section 4.4).\n");
        b.append("// Generated by tools/java2cpp (always overwritten).\n");
        b.append("// TODO: replace the alphabetical order with the JVM's real order, recorded once\n");
        b.append("// from `java -verbose:class` on the Java client.\n");
        List<TypeInfo> all = new ArrayList<>();
        for (TypeInfo t : topLevel.values()) allTypes(t, all);
        Set<String> inc = new TreeSet<>();
        for (TypeInfo t : all) if (needsClinit(t)) inc.add(t.fileBase);
        for (String s : inc) b.append("#include \"rt4/").append(s).append(".h\"\n");
        b.append("\nnamespace rt4 {\n\nvoid clinitAll() {\n");
        for (TypeInfo t : all) if (needsClinit(t)) b.append("    ").append(t.cppName).append("::clinit();\n");
        b.append("}\n\n} // namespace rt4\n");
        return b.toString();
    }

    static String emitReport() {
        StringBuilder b = new StringBuilder("# java2cpp report\n\nGenerated with every run. Counts:\n\n");
        for (Map.Entry<String, Integer> e : stats.entrySet()) b.append("- ").append(e.getKey()).append(": ").append(e.getValue()).append('\n');
        b.append("- external placeholder types: ").append(externals.size()).append('\n');
        b.append("\nRenamed members are listed in `renames.tsv`: apply them when porting bodies that use those names.\n");
        b.append("\n## Notes\n\n");
        List<String> sorted = new ArrayList<>(new LinkedHashSet<>(report));
        Collections.sort(sorted);
        for (String s : sorted) b.append("- ").append(s).append('\n');
        if (!untranslated.isEmpty()) {
            b.append("\n## Bodies left as stubs by --translate\n\n");
            for (String u : untranslated) b.append("- ").append(u).append('\n');
        }
        b.append("\n## External types\n\n");
        for (String e : externals) b.append("- `").append(e).append("`\n");
        return b.toString();
    }

    static String emitLedger() {
        StringBuilder b = new StringBuilder();
        b.append("# Porting status\n\n");
        b.append("One row per Java class (PORTING_PLAN.md section 5). `java2cpp` created this file once and never rewrites it.\n");
        b.append("Columns: skeleton generated, bodies (translated / total callables at generation), compiles, tested against the oracle, reviewed.\n\n");
        b.append("| Class | Skeleton | Bodies | Compiles | Tested | Reviewed |\n|---|---|---|---|---|---|\n");
        for (TypeInfo top : topLevel.values()) {
            List<TypeInfo> all = new ArrayList<>();
            allTypes(top, all);
            int done = 0, total = 0;
            for (TypeInfo t : all) {
                for (MethodInfo m : t.methods) if (!m.isAbstract) { total++; if (m.autoBody != null) done++; }
                for (CtorInfo c : t.ctors) { total++; if (c.autoBody != null) done++; }
                if (needsClinit(t)) total++;
            }
            b.append("| ").append(top.simpleName).append(" | yes | ").append(done).append('/').append(total).append(" | | | |\n");
        }
        return b.toString();
    }

    // ======================================================================
    // Files
    // ======================================================================

    // --refresh: rewrite files whose first line still carries the generator's marker
    // (hand-ported files replace it with "Hand-ported"), leaving ported files alone.
    static boolean refresh;
    static final Set<String> retranslate = new HashSet<>();   // classes being translated this run
    static final String GENERATED_MARK = "Generated by tools/java2cpp";

    static boolean writeIfAllowed(Path p, String content, boolean force) throws IOException {
        if (Files.exists(p) && !force) {
            String old = new String(Files.readAllBytes(p), StandardCharsets.UTF_8);
            String first = old.isEmpty() ? "" : old.substring(0, Math.max(0, old.indexOf('\n')));
            String cls = p.getFileName().toString().replaceAll("\\.(h|cpp)$", "");
            boolean stillGenerated = first.contains(GENERATED_MARK) || (first.contains(TRANSLATED_MARK) && retranslate.contains(cls));
            if (old.equals(content)) return true;   // unchanged: keep the timestamp (no rebuild)
            if (!(refresh && stillGenerated)) return false;
        }
        write(p, content);
        return true;
    }

    static void write(Path p, String content) throws IOException {
        if (p.getParent() != null) Files.createDirectories(p.getParent());
        byte[] bytes = content.getBytes(StandardCharsets.UTF_8);
        if (Files.exists(p) && Arrays.equals(Files.readAllBytes(p), bytes)) return;
        Files.write(p, bytes);
    }
}
