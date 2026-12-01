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
import java.nio.file.*;
import java.util.*;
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

        StaticJavaParser.getParserConfiguration().setLanguageLevel(ParserConfiguration.LanguageLevel.JAVA_17);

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
            if (m.isAbstract || m.isNative || m.isSync || !m.decl.getBody().isPresent()) continue;
            m.autoBody = trivialMethodBody(m, t);
            stat(m.autoBody != null ? "methods: translated" : "methods: stub");
        }
        for (CtorInfo c : t.ctors) {
            if (pendingInstance || instanceBlocks) { stat("constructors: stub"); continue; }
            trivialCtor(c, t);
            stat(c.autoBody != null ? "constructors: translated" : "constructors: stub");
        }
        if (t.ctors.isEmpty() && !t.isInterface) {
            CtorInfo c = new CtorInfo();
            c.owner = t;
            if (!pendingInstance && !instanceBlocks) c.autoBody = "";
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
        b.append("// rt4/").append(top.simpleName).append(".java -> C++11. Generated by tools/java2cpp; when porting, change this line to say Hand-ported.\n");
        b.append("#include \"rt4/").append(top.simpleName).append(".h\"\n\n");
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
        b.append(q).append("::~").append(t.simpleName).append("() {\n}\n\n");

        for (MethodInfo m : t.methods) {
            if (m.isAbstract) continue;
            b.append(memberDoc(m.original));
            b.append(m.returnType).append(' ').append(q).append("::").append(m.cppName).append('(')
                    .append(params(m.paramTypes, m.paramNames)).append(") {\n");
            if (m.autoBody != null) {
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
        if (c.autoBody != null) {
            if (c.autoInit != null) b.append(" : ").append(c.autoInit);
            b.append(" {\n").append(fieldInits);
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

    static void emitClinit(StringBuilder b, TypeInfo t) {
        b.append("// static initializers, in Java's textual order\n");
        b.append("void ").append(t.cppName).append("::clinit() {\n");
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

    static String emitExternals() {
        StringBuilder b = new StringBuilder();
        b.append("// Placeholders for the JDK, JOGL and plugin types that rt4 signatures mention.\n");
        b.append("// Generated by tools/java2cpp (always overwritten). Each one is replaced as the\n");
        b.append("// platform layer (PORTING_PLAN.md section 3) takes over the code that used it.\n");
        b.append("#ifndef RT4_GEN_JAVAEXTERNALS_H\n#define RT4_GEN_JAVAEXTERNALS_H\n\n#include \"jvm/jvm.h\"\n\nnamespace jext {\n\n");
        for (String fq : externals) {
            String n = extCpp(fq).substring("jext::".length());
            b.append("class ").append(n).append(" : public virtual jvm::JObject {};  // ").append(fq).append('\n');
        }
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
    static final String GENERATED_MARK = "Generated by tools/java2cpp";

    static boolean writeIfAllowed(Path p, String content, boolean force) throws IOException {
        if (Files.exists(p) && !force) {
            String old = new String(Files.readAllBytes(p), StandardCharsets.UTF_8);
            String first = old.isEmpty() ? "" : old.substring(0, Math.max(0, old.indexOf('\n')));
            boolean stillGenerated = first.contains(GENERATED_MARK);
            if (!old.equals(content) && !(refresh && stillGenerated)) return false;
        }
        write(p, content);
        return true;
    }

    static void write(Path p, String content) throws IOException {
        if (p.getParent() != null) Files.createDirectories(p.getParent());
        Files.write(p, content.getBytes(StandardCharsets.UTF_8));
    }
}
