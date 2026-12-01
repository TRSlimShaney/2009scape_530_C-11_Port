// Phase 1 milestone oracle: reads every archive, group and file of a JS5 disk cache through the
// real client classes (FileOnDisk -> BufferedFile -> Cache -> Js5Index -> Js5) and writes one line
// per archive and per group. tests/unit/test_cache.cpp does the same with the C++ port.
//
//   java -cp build-oracle/classes tools/java-oracle/CacheOracle.java <cache dir> <out.txt>
//
// The cache is opened read-only. DiskProvider mirrors the disk path of Js5CachedResourceProvider
// (CRC and version trailer checks); the network path belongs to Phase 4.
import rt4.*;

import java.io.*;
import java.util.zip.CRC32;

public class CacheOracle {
    static final class DiskProvider extends Js5ResourceProvider {
        final Cache master, cache;
        final int archive;
        Js5Index index;

        DiskProvider(Cache master, Cache cache, int archive) {
            this.master = master;
            this.cache = cache;
            this.archive = archive;
        }

        @Override
        public Js5Index fetchIndex() {
            if (index != null) return index;
            byte[] data = master.read(archive);
            if (data == null) return null;
            index = new Js5Index(data, Buffer.crc32(data, data.length));
            return index;
        }

        @Override
        public void prefetchGroup(int group) {
        }

        @Override
        public int getPercentageComplete(int group) {
            return 0;
        }

        @Override
        public byte[] fetchGroup(int group) {
            byte[] data = cache.read(group);
            if (data == null || data.length <= 2) return null;
            CRC32 crc = new CRC32();
            crc.update(data, 0, data.length - 2);
            if (index.groupChecksums[group] != (int) crc.getValue()) return null;
            int version = ((data[data.length - 2] & 0xFF) << 8) + (data[data.length - 1] & 0xFF);
            if (version != (index.groupVersions[group] & 0xFFFF)) return null;
            return data;
        }
    }

    static long crc(byte[] b) {
        CRC32 c = new CRC32();
        c.update(b, 0, b.length);
        return c.getValue();
    }

    static long crcInts(int[] a) {
        if (a == null) return -1;
        CRC32 c = new CRC32();
        for (int v : a) { c.update(v >>> 24); c.update(v >>> 16); c.update(v >>> 8); c.update(v); }
        return c.getValue();
    }

    static BufferedFile open(File f, int readBuffer) throws IOException {
        return new BufferedFile(new FileOnDisk(f, "r", -1L), readBuffer, 0);
    }

    public static void main(String[] args) throws Exception {
        File dir = new File(args[0]);
        PrintWriter out = new PrintWriter(new BufferedWriter(new OutputStreamWriter(new FileOutputStream(args[1]), "UTF-8")));
        BufferedFile dat = open(new File(dir, "main_file_cache.dat2"), 5200);
        BufferedFile idx255 = open(new File(dir, "main_file_cache.idx255"), 6000);
        Cache master = new Cache(255, dat, idx255, 500000);
        int archives = (int) (idx255.length() / 6);
        out.println("cache archives=" + archives + " dat2=" + dat.length());
        for (int archive = 0; archive < archives; archive++) {
            File f = new File(dir, "main_file_cache.idx" + archive);
            if (!f.exists()) {
                out.println("A " + archive + " missing");
                continue;
            }
            BufferedFile idx = open(f, 6000);
            Cache cache = new Cache(archive, dat, idx, 1000000);
            DiskProvider provider = new DiskProvider(master, cache, archive);
            boolean discard = archive % 2 == 0;
            Js5 js5 = new Js5(provider, discard, discard);
            int capacity;
            try {
                capacity = js5.capacity();
            } catch (Throwable t) {
                out.println("A " + archive + " ERR " + t.getClass().getSimpleName());
                idx.close();
                continue;
            }
            if (capacity < 0) {
                out.println("A " + archive + " noindex");
                idx.close();
                continue;
            }
            Js5Index ix = provider.index;
            out.println("A " + archive + " crc=" + ix.checksum + " ver=" + ix.version + " size=" + ix.size + " cap=" + ix.capacity
                    + " ids=" + crcInts(ix.groupIds) + " sums=" + crcInts(ix.groupChecksums) + " vers=" + crcInts(ix.groupVersions)
                    + " names=" + crcInts(ix.groupNameHashes) + " sizes=" + crcInts(ix.groupSizes) + " caps=" + crcInts(ix.groupCapacities)
                    + " name=" + (ix.groupNameHashTable == null ? -2 : ix.groupNameHashTable.get(ix.groupNameHashes == null ? 0 : ix.groupNameHashes[ix.groupIds[0]])));
            for (int g : ix.groupIds) {
                StringBuilder s = new StringBuilder("G " + archive + " " + g + " c=" + js5.getGroupCapacity(g)
                        + " fids=" + crcInts(ix.fileIds[g]) + " fnames=" + (ix.fileNameHashes == null ? -1 : crcInts(ix.fileNameHashes[g])));
                try {
                    int[] fileIds = js5.getFileIds(g);
                    for (int file : fileIds) {
                        byte[] data = js5.fetchFile(g, file);
                        s.append(' ').append(file).append(':');
                        if (data == null) s.append("null");
                        else s.append(data.length).append(':').append(crc(data));
                    }
                } catch (Throwable t) {
                    s.append(" ERR ").append(t.getClass().getSimpleName());
                }
                out.println(s);
            }
            idx.close();
        }
        dat.close();
        idx255.close();
        out.close();
    }
}
