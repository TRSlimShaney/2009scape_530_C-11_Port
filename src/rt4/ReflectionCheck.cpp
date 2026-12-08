// rt4/ReflectionCheck.java -> C++11. Hand-ported.
#include "rt4/ReflectionCheck.h"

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
void ReflectionCheck::loop(jvm::Ref<Packet> out) {
    // Protocol.loop calls this every cycle. Checks are queued only by push, which needs Java
    // reflection and is not ported, so the queue stays empty and there is nothing to answer.
    if (queue->head() == nullptr) return;
    RT4_NOT_PORTED("ReflectionCheck.loop(Packet)");
    /* Java:
    {
        while (true) {
            ReflectionCheck check = (ReflectionCheck) queue.head();
            if (check == null) {
                return;
            }
            boolean pending = false;
            int i;
            for (i = 0; i < check.size; i++) {
                if (check.fieldRequests[i] != null) {
                    if (check.fieldRequests[i].status == 2) {
                        check.errors[i] = -5;
                    }
                    if (check.fieldRequests[i].status == 0) {
                        pending = true;
                    }
                }
                if (check.methodRequests[i] != null) {
                    if (check.methodRequests[i].status == 2) {
                        check.errors[i] = -6;
                    }
                    if (check.methodRequests[i].status == 0) {
                        pending = true;
                    }
                }
            }
            if (pending) {
                return;
            }
            out.p1isaac(163);
            out.p1(0);
            i = out.offset;
            out.p4(check.id);
            for (int j = 0; j < check.size; j++) {
                if (check.errors[j] == 0) {
                    try {
                        int type = check.types[j];
                        Field field;
                        int value;
                        if (type == 0) {
                            field = (Field) check.fieldRequests[j].result;
                            value = field.getInt(null);
                            out.p1(0);
                            out.p4(value);
                        } else if (type == 1) {
                            field = (Field) check.fieldRequests[j].result;
                            field.setInt(null, check.fieldValues[j]);
                            out.p1(0);
                        } else if (type == 2) {
                            field = (Field) check.fieldRequests[j].result;
                            value = field.getModifiers();
                            out.p1(0);
                            out.p4(value);
                        }
                        Method method;
                        if (type == 3) {
                            method = (Method) check.methodRequests[j].result;
                            byte[][] args = check.methodArguments[j];
                            Object[] params = new Object[args.length];
                            for (int k = 0; k < args.length; k++) {
                                ObjectInputStream stream = new ObjectInputStream(new ByteArrayInputStream(args[k]));
                                params[k] = stream.readObject();
                            }
                            Object result = method.invoke(null, params);
                            if (result == null) {
                                out.p1(0);
                            } else if (result instanceof Number) {
                                out.p1(1);
                                out.p8(((Number) result).longValue());
                            } else if (result instanceof JagString) {
                                out.p1(2);
                                out.pjstr((JagString) result);
                            } else {
                                out.p1(4);
                            }
                        } else if (type == 4) {
                            method = (Method) check.methodRequests[j].result;
                            value = method.getModifiers();
                            out.p1(0);
                            out.p4(value);
                        }
                    } catch (ClassNotFoundException ex) {
                        out.p1(-10);
                    } catch (InvalidClassException ex) {
                        out.p1(-11);
                    } catch (StreamCorruptedException ex) {
                        out.p1(-12);
                    } catch (OptionalDataException ex) {
                        out.p1(-13);
                    } catch (IllegalAccessException ex) {
                        out.p1(-14);
                    } catch (IllegalArgumentException ex) {
                        out.p1(-15);
                    } catch (InvocationTargetException ex) {
                        out.p1(-16);
                    } catch (SecurityException ex) {
                        out.p1(-17);
                    } catch (IOException ex) {
                        out.p1(-18);
                    } catch (NullPointerException ex) {
                        out.p1(-19);
                    } catch (Exception ex) {
                        out.p1(-20);
                    } catch (Throwable ex) {
                        out.p1(-21);
                    }
                } else {
                    out.p1(check.errors[j]);
                }
            }
            out.addcrc(i);
            out.psize1(out.offset - i);
            check.unlink();
        }
    }
    */
}

// client!qg.a (Lsignlink!ll;Lclient!wa;IB)V
void ReflectionCheck::push(jvm::Ref<SignLink> signLink, jvm::Ref<Buffer> buf, jint id) {
    RT4_NOT_PORTED("ReflectionCheck.push(SignLink, Buffer, int)");
    /* Java:
    {
        ReflectionCheck check = new ReflectionCheck();
        check.size = buf.g1();
        check.id = buf.g4();
        check.methodRequests = new PrivilegedRequest[check.size];
        check.errors = new int[check.size];
        check.methodArguments = new byte[check.size][][];
        check.fieldRequests = new PrivilegedRequest[check.size];
        check.types = new int[check.size];
        check.fieldValues = new int[check.size];
        for (int i = 0; i < check.size; i++) {
            try {
                int type = buf.g1();
                String className;
                String memberName;
                int fieldValue;
                if (type == 0 || type == 1 || type == 2) {
                    className = new String(buf.gjstr().toByteArray());
                    fieldValue = 0;
                    memberName = new String(buf.gjstr().toByteArray());
                    if (type == 1) {
                        fieldValue = buf.g4();
                    }
                    check.types[i] = type;
                    check.fieldValues[i] = fieldValue;
                    check.fieldRequests[i] = signLink.getDeclaredField(memberName, classForName(className));
                } else if (type == 3 || type == 4) {
                    className = new String(buf.gjstr().toByteArray());
                    memberName = new String(buf.gjstr().toByteArray());
                    fieldValue = buf.g1();
                    String[] argClassNames = new String[fieldValue];
                    for (int j = 0; j < fieldValue; j++) {
                        argClassNames[j] = new String(buf.gjstr().toByteArray());
                    }
                    byte[][] argData = new byte[fieldValue][];
                    int k;
                    if (type == 3) {
                        for (int m = 0; m < fieldValue; m++) {
                            k = buf.g4();
                            argData[m] = new byte[k];
                            buf.gdata(k, argData[m]);
                        }
                    }
                    check.types[i] = type;
                    Class<?>[] argClasses = new Class[fieldValue];
                    for (k = 0; k < fieldValue; k++) {
                        argClasses[k] = classForName(argClassNames[k]);
                    }
                    check.methodRequests[i] = signLink.getDeclaredMethod(classForName(className), argClasses, memberName);
                    check.methodArguments[i] = argData;
                }
            } catch (ClassNotFoundException ex) {
                check.errors[i] = -1;
            } catch (SecurityException ex) {
                check.errors[i] = -2;
            } catch (NullPointerException ex) {
                check.errors[i] = -3;
            } catch (Exception ex) {
                check.errors[i] = -4;
            } catch (Throwable ex) {
                check.errors[i] = -5;
            }
        }
        queue.addTail(check);
    }
    */
}

// client!j.c (I)V
void ReflectionCheck::clear() {
    ReflectionCheck::queue = jvm::jnew<LinkedList>();
}

// client!ag.a (ILjava/lang/String;)Ljava/lang/Class;
jvm::Ref<jext::java_lang_Class> ReflectionCheck::classForName(jvm::String name) {
    RT4_NOT_PORTED("ReflectionCheck.classForName(String)");
    /* Java:
    {
        if (name.equals("B")) {
            return Byte.TYPE;
        } else if (name.equals("I")) {
            return Integer.TYPE;
        } else if (name.equals("S")) {
            return Short.TYPE;
        } else if (name.equals("J")) {
            return Long.TYPE;
        } else if (name.equals("Z")) {
            return Boolean.TYPE;
        } else if (name.equals("F")) {
            return Float.TYPE;
        } else if (name.equals("D")) {
            return Double.TYPE;
        } else if (name.equals("C")) {
            return Character.TYPE;
        } else {
            return Class.forName(name);
        }
    }
    */
}

// static initializers, in Java's textual order
void ReflectionCheck::clinit() {
    queue = jvm::jnew<LinkedList>();
}


} // namespace rt4
