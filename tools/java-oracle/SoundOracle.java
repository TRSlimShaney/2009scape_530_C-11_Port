// Phase 6 oracle (used early to check the port's sound decoders): every Vorbis sound (archive 14)
// and every synthesised sound (archive 4) of the cache decoded to PCM by the Java client, then every
// MIDI instrument (archive 15) as decoded by MidiInstrument, then songs (archive 6) rendered by
// MidiPcmStream: the title song for SONG_SECONDS_TITLE seconds and every other song for SONG_SECONDS,
// mono at 22050 Hz, read 256 samples at a time as AudioChannel does. Arrays are printed as a length and an
// FNV-1a hash. tests/unit/test_sound.cpp does the same with the
// C++ port.
//
//   java -cp build-oracle/classes tools/java-oracle/SoundOracle.java <cache dir> <out.txt>
import rt4.*;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.util.zip.CRC32;

public class SoundOracle {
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

    static BufferedFile dat;
    static Cache master;
    static String dir;

    static Js5 js5(int archive) throws IOException {
        BufferedFile idx = new BufferedFile(new FileOnDisk(new File(dir, "main_file_cache.idx" + archive), "r", -1L), 6000, 0);
        return new Js5(new DiskProvider(master, new Cache(archive, dat, idx, 1000000), archive), false, false);
    }

    static final long FNV0 = 0xcbf29ce484222325L;

    static String pcm(PcmSound s) {
        if (s == null) return "null";
        long h = FNV0;
        for (byte b : s.samples) {
            h ^= b & 0xFF;
            h *= 0x100000001b3L;
        }
        return "rate=" + s.rate + " start=" + s.start + " end=" + s.end + " loop=" + (s.pingPongLoop ? 1 : 0)
                + " samples=#" + s.samples.length + ":" + h;
    }

    static long fnv(long h, int v) {
        h ^= v & 0xFF;
        return h * 0x100000001b3L;
    }

    static String bytes(byte[] a) {
        if (a == null) return "null";
        long h = FNV0;
        for (byte b : a) h = fnv(h, b);
        return "#" + a.length + ":" + h;
    }

    static String shorts(short[] a) {
        long h = FNV0;
        for (short v : a) h = fnv(fnv(h, v >> 8), v);
        return "#" + a.length + ":" + h;
    }

    static String ints(int[] a) {
        if (a == null) return "null";
        long h = FNV0;
        for (int v : a) h = fnv(fnv(fnv(fnv(h, v >> 24), v >> 16), v >> 8), v);
        return "#" + a.length + ":" + h;
    }

    // Per note, the index of its track state in order of first use ("-" for none), run-length coded,
    // then each distinct state's fields.
    static String instrument(MidiInstrument m) throws Exception {
        java.lang.reflect.Field lookup = MidiInstrument.class.getDeclaredField("soundLookup");
        lookup.setAccessible(true);
        StringBuilder b = new StringBuilder();
        b.append("vm=").append(m.volumeMultiplier).append(" pan=").append(bytes(m.notePan))
                .append(" excl=").append(bytes(m.noteExclusiveGroup)).append(" vol=").append(bytes(m.noteVolume))
                .append(" pitch=").append(shorts(m.notePitchOffset)).append(" lookup=").append(ints((int[]) lookup.get(m)))
                .append(" states=");
        java.util.List<MidiTrackState> seen = new java.util.ArrayList<>();
        String prev = null;
        int run = 0;
        for (int n = 0; n <= 128; n++) {
            String id = null;
            if (n < 128) {
                MidiTrackState st = m.trackStates[n];
                if (st == null) id = "-";
                else {
                    int k = seen.indexOf(st);
                    if (k < 0) { seen.add(st); k = seen.size() - 1; }
                    id = Integer.toString(k);
                }
            }
            if (id != null && id.equals(prev)) { run++; continue; }
            if (prev != null) b.append(prev).append('x').append(run).append(',');
            prev = id;
            run = 1;
        }
        for (MidiTrackState st : seen)
            b.append(" {").append(st.sustainRate).append(',').append(st.vibratoDepth).append(',').append(st.attackRate)
                    .append(',').append(st.vibratoDelay).append(',').append(st.releaseRate).append(',').append(st.vibratoSpeed)
                    .append(',').append(st.decayRate).append(',').append(bytes(st.attackEnvelope)).append(',')
                    .append(bytes(st.releaseEnvelope)).append('}');
        return b.toString();
    }

    static final int SONG_SECONDS = 2, SONG_SECONDS_TITLE = 30, SONG_STEP = 1;

    // Renders one song; prints the hash of every second of output so a divergence can be located.
    static String song(Js5 songs, Js5 instruments, Js5 vorbis, Js5 synth, int group, int seconds) {
        StringBuilder b = new StringBuilder();
        try {
            Song song = Song.create(songs, group, 0);
            if (song == null) return "null";
            MidiPcmStream stream = new MidiPcmStream();
            stream.init();
            SoundBank bank = new SoundBank(synth, vorbis);
            int tries = 0;
            while (!stream.isSongReady(song, instruments, bank)) {
                if (++tries > 100) return "notready";
            }
            stream.releaseInstruments();
            stream.setVolume(255);
            stream.playSong(false, song);
            int[] buf = new int[256];
            int chunks = AudioChannel.sampleRate / 256;
            for (int s = 0; s < seconds; s++) {
                long h = FNV0;
                for (int c = 0; c < chunks; c++) {
                    java.util.Arrays.fill(buf, 0);
                    stream.read(buf, 0, 256);
                    for (int v : buf) h = fnv(fnv(fnv(fnv(h, v >> 24), v >> 16), v >> 8), v);
                }
                b.append(s == 0 ? "" : " ").append(h);
            }
        } catch (Throwable t) {
            b.append(" threw ").append(t.getClass().getSimpleName());
        }
        return b.toString();
    }

    public static void main(String[] args) throws Exception {
        dir = args[0];
        dat = new BufferedFile(new FileOnDisk(new File(dir, "main_file_cache.dat2"), "r", -1L), 5200, 0);
        BufferedFile idx255 = new BufferedFile(new FileOnDisk(new File(dir, "main_file_cache.idx255"), "r", -1L), 6000, 0);
        master = new Cache(255, dat, idx255, 500000);
        try (PrintWriter out = new PrintWriter(new OutputStreamWriter(new FileOutputStream(args[1]), StandardCharsets.UTF_8))) {
            Js5 vorbis = js5(14);
            vorbis.fetchAll();
            for (int g = 0; g < vorbis.capacity(); g++) {
                int[] files = vorbis.getFileIds(g);
                if (files == null) continue;
                for (int f : files) {
                    if (g == 0 && f == 0) continue;  // the codebook setup
                    String r;
                    try {
                        VorbisSound v = VorbisSound.create(vorbis, g, f);
                        r = v == null ? "null" : pcm(v.toPcmSound(null));
                    } catch (Throwable t) {
                        r = "threw " + t.getClass().getSimpleName();
                    }
                    out.println("vorbis " + g + "." + f + " " + r);
                }
            }
            Js5 synth = js5(4);
            synth.fetchAll();
            for (int g = 0; g < synth.capacity(); g++) {
                int[] files = synth.getFileIds(g);
                if (files == null) continue;
                for (int f : files) {
                    String r;
                    try {
                        SynthSound s = SynthSound.create(synth, g, f);
                        r = s == null ? "null" : pcm(s.toPcmSound()) + " startOffset=" + s.getStart();
                    } catch (Throwable t) {
                        r = "threw " + t.getClass().getSimpleName();
                    }
                    out.println("synth " + g + "." + f + " " + r);
                }
            }
            Js5 instruments = js5(15);
            instruments.fetchAll();
            for (int g = 0; g < instruments.capacity(); g++) {
                int[] files = instruments.getFileIds(g);
                if (files == null) continue;
                for (int f : files) {
                    String r;
                    try {
                        byte[] data = instruments.fetchFile(g, f);
                        r = data == null ? "null" : instrument(new MidiInstrument(data));
                    } catch (Throwable t) {
                        r = "threw " + t.getClass().getSimpleName();
                    }
                    out.println("instrument " + g + "." + f + " " + r);
                }
            }
            AudioChannel.init(false);
            Js5 songs = js5(6);
            songs.fetchAll();
            int title = songs.getGroupId(JagString.parse("scape main"));
            out.println("song title " + title + " " + song(songs, instruments, vorbis, synth, title, SONG_SECONDS_TITLE));
            for (int g = 0; g < songs.capacity(); g += SONG_STEP) {
                if (songs.getFileIds(g) == null) continue;
                out.println("song " + g + " " + song(songs, instruments, vorbis, synth, g, SONG_SECONDS));
            }
        }
    }
}
