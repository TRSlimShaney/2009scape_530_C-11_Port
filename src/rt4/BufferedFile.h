// rt4/BufferedFile.java -> C++11. Hand-ported.
#ifndef RT4_BUFFEREDFILE_H
#define RT4_BUFFEREDFILE_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class FileOnDisk;

// client!en
class BufferedFile : public jvm::JObject {  // Java class
public:
    jlong physicalPosition{};  // client!en.m J
    jint readLen{};  // client!en.v I
    jlong writePosition = INT64_C(-1);  // client!en.p J
    jint writeLen = 0;  // client!en.g I
    jlong readPosition = INT64_C(-1);  // client!en.w J
    jvm::Ref<FileOnDisk> file;  // client!en.s Lsignlink!qm;
    jlong physicalLength{};  // client!en.a J
    jlong virtualLength{};  // client!en.j J
    jvm::JArray<jbyte> writeBuffer;  // client!en.q [B
    jvm::JArray<jbyte> readBuffer;  // client!en.b [B
    jlong virtualPosition{};  // client!en.k J

    BufferedFile(jvm::Ref<FileOnDisk> file, jint readBufferSize, jint writeBufferSize);  // client!en.<init> (Lsignlink!qm;II)V
    jvm::Monitor monitor;  // Cache synchronizes on its data file

    virtual ~BufferedFile();

    void flush();  // client!en.a (B)V
    jlong length();  // client!en.a (I)J
    jvm::Ref<jvm::File> getFile();  // client!en.b (I)Ljava/io/File;
    void read(jint off, jvm::JArray<jbyte> b, jint len);  // client!en.a (I[BII)V
    void close();  // client!en.b (Z)V
    void fill();  // client!en.c (I)V
    void read(jvm::JArray<jbyte> b);  // client!en.a (Z[B)V
    void write(jvm::JArray<jbyte> b, jint off, jint len);  // client!en.a ([BIII)V
    void seek(jlong offset);  // client!en.a (IJ)V
};

} // namespace rt4

#endif
