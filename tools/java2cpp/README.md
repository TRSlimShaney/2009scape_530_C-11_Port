# java2cpp

Generates the C++11 skeleton of the rt4 package (PORTING_PLAN.md section 5) with
[JavaParser](https://javaparser.org) 3.28.2.

```sh
sh tools/java2cpp/run.sh           # fetches + verifies the jar, then generates into src/
sh tools/java2cpp/run.sh --force   # also overwrite src/rt4 files that already exist
```

Inputs: `client/src/main/java/rt4` and `signlink/src/main/java/rt4` (the signlink classes share the package).

## What it writes

| Output | Overwritten on rerun? |
|---|---|
| `src/rt4/<Class>.h`, `.cpp`: one pair per Java class | No, unless `--force`. Hand-ported files are safe |
| `src/rt4/gen/JavaExternals.h`: empty placeholders for JDK/JOGL/plugin types | Yes |
| `src/rt4/gen/StaticInit.cpp`: `rt4::clinitAll()` | Yes |
| `tools/java2cpp/report.md`: counts, unsupported constructs, external types | Yes |
| `tools/java2cpp/renames.tsv`: members renamed for C++ | Yes |
| `PORTING_STATUS.md`: the porting ledger | Only if missing |

## Translation rules

- **Types:** Java primitives become `jint`, `jlong` and so on. `T[]` becomes `jvm::JArray<T>`. Class types become `jvm::Ref<T>`. `String` becomes `jvm::String`, and `Object` becomes `jvm::Ref<jvm::JObject>`. `java.util.Random` becomes `jvm::JRandom`. Any other non-rt4 type becomes `jext::<fq_name>`.
- **Classes:** Java interfaces become abstract classes. A root base inherits `jvm::JObject` with `virtual` only where a class gets it through more than one path. All members are public.
- **Methods:** instance methods are `virtual` unless they are private, or final and not overriding. Methods that override get `override`. A covariant return keeps the base type (listed in the report). C++ name hiding is undone with `using Base::name;`.
- **Constants:** the generator evaluates every constant initializer with Java's own arithmetic and emits it as a literal. Primitive `static final` constants become `static constexpr`.
- **Allocation initializers:** these cover `new T[n]...`, `{...}`, `new X(consts)`, `X.staticMethod(consts)` and static field reads. Static ones go into `clinit()` in textual order. Instance ones go at the start of every constructor, after the base constructor, as in Java.
- **Bodies:** trivial ones are translated: empty methods, constant returns, getters, setters, and constructors that only call `super(params)` and assign fields. Every other body becomes `RT4_NOT_PORTED("Class.method(args)")`, with the Java source kept below it in a comment.
- **`volatile`:** primitives become `std::atomic<T>`. `synchronized` methods get a `jvm::Monitor` member and a comment at the stub.
- **Names:** C++ keywords, common system macros and names that clash in C++ get a trailing `_` (see `renames.tsv`).
- **`jvm::Uninit`:** a stubbed subclass constructor can't run the real `super(...)`. When its base has no default constructor, the base gets an `explicit Base(jvm::Uninit)` constructor. Delete it once the real chain is ported.

## Known gaps

- `clinitAll()` runs the static initializers in alphabetical order. Java runs them lazily. Record the real order from `java -verbose:class` before relying on static state.
- Anonymous classes, lambdas and local classes are not translated. The report lists them; there are none in rt4 today.
