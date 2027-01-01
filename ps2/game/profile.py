# What a client built with PROFILE=1 printed: how much of the time each thread and function had.
#   python profile.py <log of the emulator> <rt4-names.elf> <nm of the kit> [lines] [which of the profiles, from the last: 1]
import bisect, collections, re, subprocess, sys

log, program, nm = sys.argv[1:4]
lines, which = (int(sys.argv[4]) if len(sys.argv) > 4 else 25), (int(sys.argv[5]) if len(sys.argv) > 5 else 1)
names = sorted((int(a, 16), n) for a, k, n in (l.split(None, 2) for l in subprocess.run([nm, '-C', program], capture_output=True, text=True).stdout.splitlines() if re.match('[0-9a-f]{8} [tTwW] ', l)))
places = [a for a, _ in names]
parts = open(log, errors='replace').read().split('PROFILE game ')[1:]
part = parts[-which]
game = int(part.split()[0])
samples = [[int(x, 16) for x in s.split(':')] for l in part.splitlines() if re.search(r'\] P ', l) or l.startswith('P ') for s in re.sub(r'^.*?P ', '', l).split()]


def name(at):
    at &= 0x1FFFFFFF
    i = bisect.bisect_right(places, at) - 1
    return names[i][1].replace('(anonymous namespace)::', '').split('(')[0] if at >= 0x100000 and i >= 0 and at < places[-1] + 4096 else 'the system'


threads = collections.Counter(s[0] for s in samples)
print(len(parts), 'profiles;', ', '.join(f"{'game' if t == game else 'nobody' if t == 0 else 'thread %d' % t} {c * 100 / len(samples):.1f} %" for t, c in threads.most_common()))
for t, c in threads.most_common(3):
    if t == 0: continue
    print('game' if t == game else 'thread %d' % t)
    for n, k in collections.Counter(name(s[1] if name(s[1]) != 'the system' else s[2]) for s in samples if s[0] == t).most_common(lines): print('  %5.1f %%  %s' % (k * 100 / len(samples), n[:110]))
