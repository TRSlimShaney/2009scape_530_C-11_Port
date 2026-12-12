// rt4/ReflectionCheck.java -> C++11. Hand-ported.
#include "rt4/ReflectionCheck.h"

#include <vector>

#include "rt4/Buffer.h"
#include "rt4/JagString.h"
#include "rt4/LinkedList.h"
#include "rt4/Node.h"
#include "rt4/Packet.h"
#include "rt4/PrivilegedRequest.h"
#include "rt4/SignLink.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- ReflectionCheck -------------------------------------------------------

jvm::Ref<LinkedList> ReflectionCheck::queue;

ReflectionCheck::ReflectionCheck() {
}

ReflectionCheck::~ReflectionCheck() {
}

// client!t.a (Lclient!i;II)V
// Answers each check whose requests have all been answered (packet 163). The port's SignLink
// refuses every reflective request (status 2), so each entry is an error code: -5/-6 for a
// refused field/method, or the code push recorded. An entry with no request (a type push does
// not know leaves types[i] at 0) fails as Java's does, on a null request: -19.
void ReflectionCheck::loop(jvm::Ref<Packet> out) {
    while (true) {
        Ref<ReflectionCheck> check = jvm::jcast<ReflectionCheck>(queue->head());
        if (check == nullptr) {
            return;
        }
        jboolean pending = false;
        jint i;
        for (i = 0; i < check->size; i++) {
            if (check->fieldRequests[i] != nullptr) {
                if (check->fieldRequests[i]->status == 2) {
                    check->errors[i] = -5;
                }
                if (check->fieldRequests[i]->status == 0) {
                    pending = true;
                }
            }
            if (check->methodRequests[i] != nullptr) {
                if (check->methodRequests[i]->status == 2) {
                    check->errors[i] = -6;
                }
                if (check->methodRequests[i]->status == 0) {
                    pending = true;
                }
            }
        }
        if (pending) {
            return;
        }
        out->p1isaac(163);
        out->p1(0);
        i = out->offset;
        out->p4(check->id);
        for (jint j = 0; j < check->size; j++) {
            if (check->errors[j] == 0) {
                // Java reads the Field or Method from the answered request and reads, writes or
                // invokes it. A request answered with status 1 never comes from the port's
                // SignLink, so what is left is Java's NullPointerException on a missing request.
                out->p1(-19);
            } else {
                out->p1(check->errors[j]);
            }
        }
        out->addcrc(i);
        out->psize1(out->offset - i);
        check->unlink();
    }
}

// client!qg.a (Lsignlink!ll;Lclient!wa;IB)V
void ReflectionCheck::push(jvm::Ref<SignLink> signLink, jvm::Ref<Buffer> buf, jint id) {
    Ref<ReflectionCheck> check = jnew<ReflectionCheck>();
    check->size = buf->g1();
    check->id = buf->g4();
    check->methodRequests = JArray<Ref<PrivilegedRequest> >(check->size);
    check->errors = JArray<jint>(check->size);
    check->methodArguments = JArray<JArray<JArray<jbyte> > >(check->size);
    check->fieldRequests = JArray<Ref<PrivilegedRequest> >(check->size);
    check->types = JArray<jint>(check->size);
    check->fieldValues = JArray<jint>(check->size);
    for (jint i = 0; i < check->size; i++) {
        try {
            jint type = buf->g1();
            jvm::String className;
            jvm::String memberName;
            jint fieldValue;
            if (type == 0 || type == 1 || type == 2) {
                className = jvm::newStringLatin1(buf->gjstr()->toByteArray());
                fieldValue = 0;
                memberName = jvm::newStringLatin1(buf->gjstr()->toByteArray());
                if (type == 1) {
                    fieldValue = buf->g4();
                }
                check->types[i] = type;
                check->fieldValues[i] = fieldValue;
                check->fieldRequests[i] = signLink->getDeclaredField(memberName, classForName(className));
            } else if (type == 3 || type == 4) {
                className = jvm::newStringLatin1(buf->gjstr()->toByteArray());
                memberName = jvm::newStringLatin1(buf->gjstr()->toByteArray());
                fieldValue = buf->g1();
                std::vector<jvm::String> argClassNames(fieldValue);
                for (jint j = 0; j < fieldValue; j++) {
                    argClassNames[j] = jvm::newStringLatin1(buf->gjstr()->toByteArray());
                }
                JArray<JArray<jbyte> > argData(fieldValue);
                jint k;
                if (type == 3) {
                    for (jint m = 0; m < fieldValue; m++) {
                        k = buf->g4();
                        argData[m] = JArray<jbyte>(k);
                        buf->gdata(k, argData[m]);
                    }
                }
                check->types[i] = type;
                JArray<Ref<jext::java_lang_Class> > argClasses(fieldValue);
                for (k = 0; k < fieldValue; k++) {
                    argClasses[k] = classForName(argClassNames[k]);
                }
                check->methodRequests[i] = signLink->getDeclaredMethod(classForName(className), argClasses, memberName);
                check->methodArguments[i] = argData;
            }
        } catch (const jvm::ClassNotFoundException& ex) {
            check->errors[i] = -1;
        } catch (const jvm::SecurityException& ex) {
            check->errors[i] = -2;
        } catch (const jvm::NullPointerException& ex) {
            check->errors[i] = -3;
        } catch (const jvm::Exception& ex) {
            check->errors[i] = -4;
        } catch (const jvm::Throwable& ex) {
            check->errors[i] = -5;
        }
    }
    queue->addTail(check);
}

// client!j.c (I)V
void ReflectionCheck::clear() {
    ReflectionCheck::queue = jvm::jnew<LinkedList>();
}

// client!ag.a (ILjava/lang/String;)Ljava/lang/Class;
// Java: the primitive classes for B, I, S, J, Z, F, D and C, otherwise Class.forName. Native code
// has no classes to find. The server names the client's classes by their obfuscated names
// ("client", "na", ...), which the deob, whose classes are rt4.*, does not have either: Java
// throws ClassNotFoundException (-1), and so does the port, for every name but the JDK's. The
// JDK's classes are found, and SignLink then refuses to reflect on them (their class loader is
// null): the port returns a placeholder for those, which its SignLink refuses in the same way.
// (Names in rt4.* are the one difference: Java finds those and answers for real.)
jvm::Ref<jext::java_lang_Class> ReflectionCheck::classForName(jvm::String name) {
    if (name == "B" || name == "I" || name == "S" || name == "J" || name == "Z" || name == "F" || name == "D" || name == "C") {
        return jnew<jext::java_lang_Class>();
    }
    if (jvm::startsWith(name, "java.") || jvm::startsWith(name, "javax.") || jvm::startsWith(name, "sun.") || jvm::startsWith(name, "jdk.")
        || jvm::startsWith(name, "com.sun.")) {
        return jnew<jext::java_lang_Class>();
    }
    throw jvm::ClassNotFoundException(name);
}

// static initializers, in Java's textual order
void ReflectionCheck::clinit() {
    queue = jvm::jnew<LinkedList>();
}


} // namespace rt4
