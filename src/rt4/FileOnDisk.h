// rt4/FileOnDisk.java -> C++11. Hand-ported.
#ifndef RT4_FILEONDISK_H
#define RT4_FILEONDISK_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

// signlink!qm
class FileOnDisk : public jvm::JObject {  // Java class
public:
    jvm::Ref<jvm::RandomAccessFile> randomAccessFile;  // signlink!qm.c Ljava/io/RandomAccessFile;
    jvm::Ref<jvm::File> file;  // signlink!qm.b Ljava/io/File;
    jlong maxLength{};  // signlink!qm.a J
    jlong offset{};  // signlink!qm.d J

    FileOnDisk(jvm::Ref<jvm::File> file, jvm::String mode, jlong maxLength);  // signlink!qm.<init> (Ljava/io/File;Ljava/lang/String;J)V
    virtual ~FileOnDisk();

    void seek(jlong offset);  // signlink!qm.a (BJ)V
    void finalize();  // signlink!qm.finalize ()V
    void write(jvm::JArray<jbyte> src, jint len, jint off);  // signlink!qm.a (I[BII)V
    jint read(jint off, jint len, jvm::JArray<jbyte> bytes);  // signlink!qm.a (III[B)I
    void close();  // signlink!qm.b (I)V
    jlong length();  // signlink!qm.c (I)J
    jvm::Ref<jvm::File> getFile();  // signlink!qm.a (I)Ljava/io/File;
};

} // namespace rt4

#endif
