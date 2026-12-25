// See PortFile.h.
#include "rt4/PortFile.h"

#include "rt4/SignLink.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

void PortFile::write(const std::string& name, const std::string& text) {
    const jvm::String path = SignLink::homeDir + name;
    jvm::JArray<int8_t> bytes((int)text.size());
    for (int i = 0; i < bytes.length(); i++) bytes[i] = (int8_t)text[(size_t)i];
    try {
        // beside it first: what is there stays if this fails
        jvm::File file(path), beside(path + ".tmp");
        beside.delete_();
        {
            jvm::RandomAccessFile out(jvm::jnew<jvm::File>(beside.getPath()), "rw");
            out.write(bytes, 0, bytes.length());
            out.close();
        }
        file.delete_();
        beside.renameTo(file);
    } catch (const jvm::Exception&) {
        jvm::eprintln("Can't write " + path);
    }
}

std::string PortFile::read(const std::string& name) {
    const jvm::String path = SignLink::homeDir + name;
    std::string text;
    if (!jvm::File(path).exists()) return text;
    try {
        jvm::RandomAccessFile in(jvm::jnew<jvm::File>(path), "r");
        jvm::JArray<int8_t> bytes((int)in.length());
        int read = 0;
        while (read < bytes.length()) {
            const int n = in.read(bytes, read, bytes.length() - read);
            if (n <= 0) break;
            read += n;
        }
        in.close();
        for (int i = 0; i < read; i++) text += (char)bytes[i];
    } catch (const jvm::Exception&) {
        jvm::eprintln("Can't read " + path);
    }
    return text;
}

} // namespace rt4
