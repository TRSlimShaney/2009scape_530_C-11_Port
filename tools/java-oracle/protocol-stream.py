"""Writes tests/data/protocol530.txt: the server packet stream the protocol oracle feeds to both clients.

    python tools/java-oracle/protocol-stream.py [<cache dir>]   (default testdata/cache530)

Each `cycle` line starts a client cycle (Protocol.loop); each `packet <opcode> <hex payload>` line is one
server packet without its framing (the oracles add the opcode byte and, for variable-length packets,
the size, from Protocol.PACKET_LENGTHS). The payloads are encoded as the 530 client decodes them in
Protocol.readPacketInternal and readZonePacket. Local tiles refer to the Lumbridge pass of
SceneOracle (the local player stands on local tile 21,16; NPC slots 0-8; player slots 1-4).
"""
import os
import struct
import sys

sys.dont_write_bytecode = True  # leave no tools/__pycache__ behind
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
from js5server import Cache, decompress  # noqa: E402

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
CACHE = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'testdata', 'cache530')

# ---- encoders: the inverse of the client's Buffer reads ----

def p1(v): return bytes([v & 0xFF])
def p1add(v): return bytes([(v + 128) & 0xFF])          # g1add
def p1sub(v): return bytes([(128 - v) & 0xFF])          # g1sub
def p1neg(v): return bytes([(-v) & 0xFF])               # g1neg, g1bneg
def p2(v): return bytes([(v >> 8) & 0xFF, v & 0xFF])    # g2, g2b
def p2add(v): return bytes([(v >> 8) & 0xFF, (v + 128) & 0xFF])  # g2add, g2badd
def ip2(v): return bytes([v & 0xFF, (v >> 8) & 0xFF])   # ig2, ig2b
def ip2add(v): return bytes([(v + 128) & 0xFF, (v >> 8) & 0xFF])  # ig2add
def p3(v): return bytes([(v >> 16) & 0xFF, (v >> 8) & 0xFF, v & 0xFF])
def ip3(v): return bytes([v & 0xFF, (v >> 8) & 0xFF, (v >> 16) & 0xFF])
def p4(v): return bytes([(v >> 24) & 0xFF, (v >> 16) & 0xFF, (v >> 8) & 0xFF, v & 0xFF])
def ip4(v): return bytes([v & 0xFF, (v >> 8) & 0xFF, (v >> 16) & 0xFF, (v >> 24) & 0xFF])
def mp4(v): return bytes([(v >> 16) & 0xFF, (v >> 24) & 0xFF, v & 0xFF, (v >> 8) & 0xFF])   # mg4
def imp4(v): return bytes([(v >> 8) & 0xFF, v & 0xFF, (v >> 24) & 0xFF, (v >> 16) & 0xFF])  # img4
def p8(v): return p4((v >> 32) & 0xFFFFFFFF) + p4(v & 0xFFFFFFFF)
def pjstr(s): return s.encode('latin-1') + b'\0'
def psmarts(v): return p1(v) if 0 <= v < 128 else p2(v + 0x8000)


def base37(name):
    v = 0
    for c in name[:12]:
        v *= 37
        if 'A' <= c <= 'Z': v += 1 + ord(c) - ord('A')
        elif 'a' <= c <= 'z': v += 1 + ord(c) - ord('a')
        elif '0' <= c <= '9': v += 27 + ord(c) - ord('0')
    while v % 37 == 0 and v != 0:
        v //= 37
    return v


def comp(iface, child): return iface << 16 | child


def name_hash(name):
    # JagString.getHash of the lower-cased name, as Js5.getGroupId looks it up
    h = 0
    for c in name.lower().encode('latin-1'):
        h = (h * 31 + c) & 0xFFFFFFFF
    return h - (1 << 32) if h >= 1 << 31 else h


def named_group(cache, archive, name):
    """The single file of a named group (Js5.fetchFile(group, "")), from the disk cache."""
    d = decompress(cache.read(255, archive))
    protocol, p = d[0], 1
    if protocol >= 6:
        p += 4
    flags = d[p]
    p += 1
    count = struct.unpack('>H', d[p:p + 2])[0]
    p += 2
    ids, last = [], 0
    for _ in range(count):
        last += struct.unpack('>H', d[p:p + 2])[0]
        p += 2
        ids.append(last)
    assert flags & 1, 'archive %d has no names' % archive
    hashes = struct.unpack('>%di' % count, d[p:p + 4 * count])
    group = ids[hashes.index(name_hash(name))]
    return decompress(cache.read(archive, group))


def huffman_codes(lengths):
    # HuffmanCodec's constructor: each symbol's codeword, left-aligned in 32 bits
    nxt, codes = [0] * 33, [0] * len(lengths)
    for sym, n in enumerate(lengths):
        if n == 0:
            continue
        bit = (1 << (32 - n)) & 0xFFFFFFFF
        cw = nxt[n]
        codes[sym] = cw
        if cw & bit == 0:
            for i in range(n - 1, 0, -1):
                parent = nxt[i]
                if cw != parent:
                    break
                mask = (1 << (32 - i)) & 0xFFFFFFFF
                if parent & mask:
                    nxt[i] = nxt[i - 1]
                    break
                nxt[i] = mask | parent
            ncw = cw | bit
        else:
            ncw = nxt[n - 1]
        nxt[n] = ncw
        for i in range(n + 1, 33):
            if cw == nxt[i]:
                nxt[i] = ncw
    return codes


HUFFMAN = named_group(Cache(CACHE), 10, 'huffman')
CODES = huffman_codes(HUFFMAN)


def huffman(text):
    """WordPack.encode: the length as a smart, then each byte's codeword, most significant bit first."""
    data = text.encode('latin-1')
    bits = []
    for c in data:
        n = HUFFMAN[c]
        bits += [(CODES[c] >> (31 - i)) & 1 for i in range(n)]
    bits += [0] * ((-len(bits)) % 8)
    return psmarts(len(data)) + bytes(int(''.join(map(str, bits[i:i + 8])), 2) for i in range(0, len(bits), 8))


def public_chat(text, colour=0, effect=0, rights=0):
    # player mask 0x80: colour and effect, the sender's rights (0 none, 1 mod, 2 admin), the message
    msg = huffman(text)
    # the client copies the message with Buffer.igdata, last byte first
    return ip2(colour << 8 | effect) + p1(rights) + p1(len(msg)) + msg[::-1]


class Bits:
    """The client's bit access (Buffer.gBits): most significant bit first."""
    def __init__(self):
        self.bits = []

    def put(self, n, v):
        self.bits += [(v >> (n - 1 - i)) & 1 for i in range(n)]

    def signed5(self, v):
        self.put(5, v & 0x1F)

    def end(self, terminator_bits, terminator, rest):
        # the reader takes another entity while at least this many bits are left (Buffer.availableBits);
        # end with the terminator id only when it would otherwise read past the last entity
        need = 11 if terminator_bits == 11 else 27
        pad = (-len(self.bits)) % 8
        if pad + 8 * len(rest) >= need:
            self.put(terminator_bits, terminator)
        self.bits += [0] * ((-len(self.bits)) % 8)
        return bytes(int(''.join(map(str, self.bits[i:i + 8])), 2) for i in range(0, len(self.bits), 8)) + rest


def ext_flags(flags, more):
    # one byte, or two when the flags need the high byte (the `more` bit says a second byte follows)
    if flags > 0xFF:
        return p1((flags & 0xFF) | more) + p1(flags >> 8)
    return p1(flags)


# male identikit per body slot (PlayerAppearance.BASE_PART_MAP of MALE_FEATURES 0-6): hair, jaw,
# torso, arms, hands, legs, feet; the other slots are empty
MALE_KITS = {8: 0, 11: 10, 4: 18, 6: 26, 9: 33, 7: 36, 10: 42}


def appearance(name, npc=-1, female=0, colors=(0, 0, 0, 0, 0)):
    b = p1(female) + p1(255) + p1(255)  # flags, no skull, no prayer icon
    if npc != -1:
        b += p2(65535) + p2(npc) + p1(0)
    else:
        for slot in range(12):
            b += p2(256 + MALE_KITS[slot]) if slot in MALE_KITS else p1(0)
    b += bytes(colors) + p2(1426) + p8(base37(name)) + p1(3) + p1(3) + p1(255) + p1(0)
    return p1add(len(b)) + b

# ---- server opcodes (ServerProt) ----
VARP_SMALL, VARP_LARGE, VARBIT_SMALL, VARBIT_LARGE = 60, 226, 37, 84
CLIENT_SETVARC_SMALL, CLIENT_SETVARC_LARGE, IF_SETTEXT2, IF_SETTEXT3 = 65, 69, 48, 123
MESSAGE_GAME, UPDATE_STAT, UPDATE_RUNENERGY, UPDATE_RUNWEIGHT, CHAT_FILTER_SETTINGS = 70, 38, 234, 159, 232
IF_OPENTOP, IF_OPENSUB, IF_CLOSESUB, IF_SETNPCHEAD, IF_SETPLAYERHEAD, IF_SETANIM = 155, 145, 149, 73, 66, 36
IF_SETTEXT1, IF_SETCOLOUR, IF_SETHIDE, IF_SETPOSITION, IF_SETANGLE, INTERFACE_ANIMATE_ROTATE = 171, 2, 21, 119, 132, 207
UPDATE_INV_PARTIAL, UPDATE_INV_FULL, SET_INTERFACE_SETTINGS, WIDGETSTRUCT_SETTING = 22, 105, 165, 9
SET_INTERACTION, SET_WALK_TEXT, DELETE_INVENTORY = 44, 160, 191
UPDATE_ZONE_PARTIAL_ENCLOSED, UPDATE_ZONE_PARTIAL_FOLLOWS = 230, 26
OBJ_ADD, OBJ_DEL, OBJ_COUNT, LOC_ADD, LOC_DEL, MAP_PROJANIM_2, SPOTANIM_SPECIFIC = 135, 240, 14, 179, 195, 16, 17
NPC_ANIM_SPECIFIC, SPOTANIM_ENTITY, HINT_ARROW, CAM_SHAKE, CAM_FORCEANGLE, CAM_RESET = 102, 56, 217, 27, 187, 24
SET_MINIMAP_STATE, UPDATE_REBOOT_TIMER, GRAND_EXCHANGE_OFFERS = 192, 85, 116
PLAYER_INFO, NPC_INFO, REBUILD_NORMAL, REBUILD_REGION = 225, 32, 162, 214
MESSAGE_PRIVATE, MESSAGE_PRIVATE_ECHO, MESSAGE_CLANCHANNEL = 0, 71, 54
MESSAGE_QUICKCHAT_PRIVATE, MESSAGE_QUICKCHAT_PRIVATE_ECHO = 247, 141
SYNTH_SOUND, SOUND_AREA, MIDI_SONG, MIDI_JINGLE = 172, 97, 4, 208
LOGOUT = 86
UPDATE_FRIENDLIST, FRIENDLIST_LOADED, UPDATE_IGNORELIST, JOIN_CLAN_CHAT, UPDATE_CLAN = 62, 197, 126, 55, 196
RESET_ANIMS, FORCE_VARP_REFRESH, TELEPORT_LOCAL_PLAYER = 131, 128, 13
LAST_LOGIN_INFO, URL_OPEN, SET_SETTINGS_STRING, REFLECTION_CHEAT_CHECK = 164, 42, 142, 114

cycles = []
track = [0]


def cycle(label):
    cycles.append((label, []))


def packet(opcode, payload):
    cycles[-1][1].append((opcode, payload))


def raw(data):
    """Bytes the server sends outside a packet (the login handshake)."""
    cycles[-1][1].append(('raw', data))


def login(user, password, hop=False):
    """The player logs in at the start of this cycle (the oracles call LoginManager.startLogin).
    hop: with no world chosen (Player.worldId -1), so the client first asks the world list server
    which world to use."""
    cycles[-1][1].append(('login', user + ' ' + password + (' hop' if hop else '')))


def worldlist():
    """The login screen's world switcher fetches the world list in this cycle (WorldList.fetch, as
    its script op does each cycle)."""
    cycles[-1][1].append(('worldlist', ''))


CTRL, SHIFT = 1, 2


def mouse(x, y, pressed=0, click=0, keys=0):
    """Where the mouse is from the start of this cycle; pressed: the left button is held; click:
    it went down this cycle (Protocol.loop sends the click and runs processDefaultAction); keys:
    CTRL and SHIFT held (until the next mouse line)."""
    cycles[-1][1].append(('mouse', '%d %d %d %d %d' % (x, y, pressed, click, keys)))


def type_text(text):
    """Keys typed at the start of this cycle: each character as Keyboard.keyTyped queues it, a
    newline as Keyboard.keyPressed queues Enter."""
    cycles[-1][1].append(('type', text.encode('latin-1')))


def signlink():
    """From this cycle on, GameShell.signLink is the oracles' stand-in: no thread, and each request
    queued in a cycle is answered at the start of the next (reverse DNS: "oracle.example"; opening
    a URL: done, or failed when the URL ends in "fail"; anything else, reflection included:
    refused, status 2)."""
    cycles[-1][1].append(('signlink', ''))


def drop():
    """The connection breaks in this cycle: the client's next read of the socket throws an
    IOException (once)."""
    cycles[-1][1].append(('drop', ''))


def stall(loops):
    """The login screen's loops run this many more times in this cycle with nothing new from the
    server or the SignLink (the client's main loop polls them every 20 ms)."""
    cycles[-1][1].append(('stall', str(loops)))


def listen(chunks):
    """Before this cycle, this many more 20 ms chunks of the sound effects and the music are
    mixed (time passing on the audio thread, as for a jingle to end)."""
    cycles[-1][1].append(('listen', str(chunks)))


def tracknum():
    track[0] += 1
    return track[0]


DIALOGUE = comp(752, 11)  # the chatbox's dialogue layer

cycle("first")  # nothing arrives: the client sends its own packets (preferences, ...)

cycle("vars")
packet(VARP_SMALL, p2add(173) + p1neg(1))                     # run mode on
packet(VARP_LARGE, p4(1000) + p2add(281))
packet(VARBIT_SMALL, p1add(1) + ip2(1))
packet(VARBIT_LARGE, ip4(3) + ip2add(2))
packet(MESSAGE_GAME, pjstr("Welcome back to the port."))
packet(MESSAGE_GAME, pjstr("Hans:tradereq:"))
packet(UPDATE_STAT, p1add(50) + imp4(101333) + p1(0))
packet(UPDATE_STAT, p1add(99) + imp4(13034431) + p1(3))
packet(UPDATE_STAT, p1add(7) + imp4(650) + p1(18))
packet(UPDATE_RUNENERGY, p1(77))
packet(UPDATE_RUNWEIGHT, p2(23))
packet(CHAT_FILTER_SETTINGS, p1(1) + p1(2) + p1(0))
packet(CLIENT_SETVARC_SMALL, ip2(tracknum()) + p1neg(5) + ip2add(10))
packet(CLIENT_SETVARC_LARGE, ip2add(tracknum()) + p4(123456) + p2add(11))
packet(IF_SETTEXT2, p2(tracknum()) + pjstr("alpha") + ip2add(3))
packet(IF_SETTEXT3, ip2(4) + p2add(tracknum()) + pjstr("beta"))

cycle("dialogue")
packet(IF_OPENTOP, p1(0) + mp4(DIALOGUE) + p2add(tracknum()) + p2(241))
packet(IF_SETNPCHEAD, p2add(0) + ip4(comp(241, 2)) + ip2(tracknum()))
packet(IF_SETANIM, mp4(comp(241, 2)) + ip2(9847) + p2add(tracknum()))
packet(IF_SETTEXT1, mp4(comp(241, 3)) + pjstr("Hans") + p2add(tracknum()))
packet(IF_SETTEXT1, mp4(comp(241, 4)) + pjstr("Welcome to Lumbridge, adventurer!") + p2add(tracknum()))
packet(IF_SETCOLOUR, imp4(comp(241, 4)) + p2add(tracknum()) + ip2add(0x7C00))
packet(IF_SETHIDE, p1neg(1) + p2(tracknum()) + ip4(comp(241, 1)))
packet(IF_SETPOSITION, p2add(tracknum()) + ip4(comp(241, 5)) + p2(30) + p2add(60))

cycle("heads")
packet(IF_SETHIDE, p1neg(0) + p2(tracknum()) + ip4(comp(241, 1)))
packet(IF_SETPLAYERHEAD, ip2add(tracknum()) + imp4(comp(241, 1)))
packet(IF_SETANIM, mp4(comp(241, 1)) + ip2(9847) + p2add(tracknum()))
packet(IF_SETANGLE, p2(100) + p2add(tracknum()) + ip2add(800) + ip2add(50) + p4(comp(241, 2)))
packet(INTERFACE_ANIMATE_ROTATE, mp4(comp(241, 2)) + p2add(tracknum()) + p2(0) + p2add(4))

cycle("inventory")
packet(UPDATE_INV_PARTIAL, p4(comp(149, 0)) + p2(93)
       + psmarts(0) + p2(1355 + 1) + p1(1)
       + psmarts(5) + p2(0)
       + psmarts(27) + p2(995 + 1) + p1(255) + p4(1000))
equipment = [(0, 1153), (3, 1277), (4, 1115), (5, 1189), (7, 1067), (10, 1061)]
inv = b''
for slot in range(14):
    item = dict(equipment).get(slot, -1)
    inv += p1sub(1 if item != -1 else 0) + p2(item + 1)
packet(UPDATE_INV_FULL, p4(-1) + p2(94) + p2(14) + inv)
packet(SET_INTERFACE_SETTINGS, ip2(tracknum()) + ip2(27) + p4(comp(149, 0)) + p2add(0) + imp4(1150))
packet(WIDGETSTRUCT_SETTING, ip2add(5) + ip4(comp(149, 0)) + p2add(tracknum()) + ip2(27) + p2add(0))
packet(SET_INTERACTION, ip2add(65535) + p1(1) + p1(2) + pjstr("Challenge"))
packet(SET_WALK_TEXT, pjstr("Walk there"))
packet(DELETE_INVENTORY, ip2(90))

cycle("world")
zone = (p1(OBJ_ADD) + ip2add(1000) + p1neg(3 << 4 | 3) + ip2(500) + ip2(995)
        + p1(OBJ_ADD) + ip2add(1000) + p1neg(5 << 4 | 1) + ip2(1) + ip2(1351)
        + p1(LOC_ADD) + p1add(10 << 2 | 0) + p1(6 << 4 | 6) + p2add(1276)
        + p1(LOC_DEL) + p1neg(10 << 2 | 0) + p1(2 << 4 | 6)
        + p1(MAP_PROJANIM_2) + p1(4 << 4 | 1) + p1(-3 & 0xFF) + p1(4) + p2(0) + p2(76) + p1(40) + p1(30) + p2(10) + p2(40) + p1(16) + p1(64)
        + p1(SPOTANIM_SPECIFIC) + p1(2 << 4 | 2) + p2(92) + p1(0) + p2(5)
        + p1(OBJ_COUNT) + p1(3 << 4 | 3) + p2(995) + p2(500) + p2(750))
packet(UPDATE_ZONE_PARTIAL_ENCLOSED, p1add(16) + p1sub(16) + zone)
packet(NPC_ANIM_SPECIFIC, ip2(1) + p1sub(0) + p2(422))
packet(SPOTANIM_ENTITY, p2(0) + ip2(50) + imp4(1 << 29 | 2) + ip2add(1))
packet(SPOTANIM_ENTITY, p2(2) + ip2(0) + imp4(1 << 28 | 1) + ip2add(92))
packet(HINT_ARROW, p1(0 << 6 | 1) + p1(0) + p2(4) + b'\0\0\0' + p2(65535))
packet(CAM_SHAKE, p2(tracknum()) + p1(1) + p1(2) + p1(10) + p1(3) + p2(100))

cycle("social")
packet(CAM_FORCEANGLE, ip2(1024) + p2(tracknum()) + p2(300))
packet(SET_MINIMAP_STATE, p1(2))
packet(UPDATE_REBOOT_TIMER, p2(120))
packet(GRAND_EXCHANGE_OFFERS, p1(0) + p1(0) + bytes(18))  # an empty offer; the packet is always 20 bytes
packet(UPDATE_FRIENDLIST, p8(base37("bob")) + p2(1) + p1(0) + pjstr("World 1"))
packet(UPDATE_FRIENDLIST, p8(base37("alice") | 1 << 63) + p2(0) + p1(2))
packet(FRIENDLIST_LOADED, p1(2))
packet(UPDATE_IGNORELIST, p8(base37("spammer")) + p8(base37("bot42")))
packet(JOIN_CLAN_CHAT, p8(base37("owner")) + p8(base37("lumbridge")) + p1(0) + p1(2)
       + p8(base37("zed")) + p2(1) + p1(1) + pjstr("World 1")
       + p8(base37("amy")) + p2(2) + p1(-1 & 0xFF) + pjstr("World 2"))
packet(UPDATE_CLAN, p8(base37("max")) + p2(1) + p1(3) + pjstr("World 1"))

cycle("reset")
packet(CAM_RESET, p2(tracknum()))
packet(SET_MINIMAP_STATE, p1(0))
packet(RESET_ANIMS, b'')
packet(FORCE_VARP_REFRESH, b'')
packet(IF_CLOSESUB, p2(tracknum()) + p4(DIALOGUE))
packet(UPDATE_ZONE_PARTIAL_FOLLOWS, p1neg(16) + p1(16))
packet(OBJ_DEL, p1sub(5 << 4 | 1) + p2(1351))
packet(TELEPORT_LOCAL_PLAYER, p1sub(23) + p1add(0 << 1 | 1) + p1(18))

cycle("idle")

# An inventory drag (no packets from the server): the mouse over slot 0 (the menu is built at the
# mouse when the frame is drawn), pressed there (Protocol.loop: the click event, then
# processDefaultAction picks the object up), moved to slot 5 and held for five cycles, then
# released: Protocol.loop swaps the objects in the component and sends the move (opcode 231)
cycle("drag-hover")
mouse(580, 235)
cycle("drag-press")
mouse(580, 235, 1, 1)
for i in range(5):
    cycle("drag-move%d" % i)
    mouse(622, 271, 1)
cycle("drag-release")
mouse(622, 271)

# A shift-click on the scene (Cheat.shiftClick, on by default): MiniMenu.processClick takes the
# second entry instead of the top one
cycle("shift-hover")
mouse(178, 205, keys=SHIFT)
cycle("shift-click")
mouse(178, 205, 1, 1, keys=SHIFT)
cycle("shift-done")
mouse(178, 205)

# Cheat commands typed into the chat: Protocol.loop hands the keys to the chatbox's key hooks;
# on Enter its script sends "::" lines to Cheat.execute (op 5008), which acts on the ones it
# knows and sends each to the server (opcode 44). ::tween and ::shiftclick are toggles, typed
# twice to put them back; ::qa_op_test (the menus list hidden ops) has no way back, so the oracles
# clear it when the protocol phase ends.
for i, command in enumerate(["::tween", "::tween", "::shiftclick", "::shiftclick", "::qa_op_test", "::noclip"]):
    cycle("cheat%d" % i)
    type_text(command + "\n")

cycle("resizable")
packet(IF_OPENSUB, ip2add(746) + p1add(0) + ip2add(tracknum()))

# PLAYER_INFO: the local player, then the players in the list (1, 2, 3, 4 as the scene set them up),
# then players added, then each flagged player's extended info in that order
cycle("players")
b = Bits()
b.put(1, 1); b.put(2, 1); b.put(3, 1); b.put(1, 1)          # self walks, has extended info
b.put(8, 4)
b.put(1, 0)                                                   # 1: no change
b.put(1, 1); b.put(2, 1); b.put(3, 4); b.put(1, 0)            # 2: walks
b.put(1, 1); b.put(2, 2); b.put(1, 1); b.put(3, 6); b.put(3, 6); b.put(1, 1)  # 3: runs, extended
b.put(1, 1); b.put(2, 3)                                      # 4: removed
b.put(11, 5); b.put(1, 1); b.signed5(-2); b.put(3, 2); b.put(1, 1); b.signed5(1)   # 5 added
b.put(11, 6); b.put(1, 1); b.signed5(2); b.put(3, 0); b.put(1, 1); b.signed5(-1)   # 6 added
ext = (ext_flags(0x28, 0x10) + p2(866) + p1(0) + pjstr("~Hello from the port")      # self: anim, chat
       + ext_flags(0x201, 0x10) + psmarts(7) + p1add(1) + p1sub(128) + psmarts(3) + p1sub(1)  # 3: two hits
       + ext_flags(0x06, 0x10) + appearance("newbie") + p2add(32768 + 2047)          # 5: appearance, face self
       + ext_flags(0x44, 0x10) + appearance("chickenman", npc=41) + p2(3300) + ip2add(3200))  # 6: as an NPC
packet(PLAYER_INFO, b.end(11, 2047, ext))

cycle("players2")
b = Bits()
b.put(1, 1); b.put(2, 0)                                      # self: extended info only
b.put(8, 5)
b.put(1, 1); b.put(2, 0)                                      # 1: extended info only
b.put(1, 0); b.put(1, 0)                                      # 2, 3
b.put(1, 1); b.put(2, 1); b.put(3, 7); b.put(1, 0)            # 5: walks
b.put(1, 0)                                                   # 6
ext = (ext_flags(0x900, 0x10) + p1neg(1) + ip2(422) + p1add(0) + p2(1) + ip2(1) + mp4(80 << 16 | 0)  # self: slot anim, spot anim
       + ext_flags(0x400, 0x10) + p1neg(20) + p1(16) + p1add(20) + p1(18) + ip2(0) + ip2(30) + p1neg(0))  # 1: forced move
packet(PLAYER_INFO, b.end(11, 2047, ext))

# NPC_INFO: the NPCs in the list (0-8 as the scene set them up), then NPCs added, then extended info
cycle("npcs")
b = Bits()
b.put(8, 9)
b.put(1, 0)                                                   # 0
b.put(1, 1); b.put(2, 1); b.put(3, 3); b.put(1, 0)            # 1: walks
b.put(1, 1); b.put(2, 2); b.put(1, 1); b.put(3, 2); b.put(3, 2); b.put(1, 1)  # 2: runs, extended
b.put(1, 1); b.put(2, 0)                                      # 3: extended only
b.put(1, 1); b.put(2, 3)                                      # 4: removed
for _ in range(4): b.put(1, 0)                                # 5-8
b.put(15, 20); b.put(1, 1); b.put(3, 3); b.put(1, 1); b.signed5(-1); b.put(14, 1); b.signed5(2)  # 20 added
ext = (ext_flags(0x50, 0x8) + p1(7) + p1neg(1) + p1sub(200) + p2(422) + p1(0)                    # 2: hit, anim
       + ext_flags(0xA4, 0x8) + p2add(32768 + 2047) + p2add(1) + ip4(60 << 16 | 2) + pjstr("Cluck!")  # 3: face, spot anim, chat
       + ext_flags(0x301, 0x8) + ip2(2) + p1neg(1) + ip2(422) + p1sub(0) + p2(1) + p2add(3300) + p2(3210))  # 20: type, slots, face
packet(NPC_INFO, b.end(15, 32767, ext))
b = Bits()
b.put(1, 1); b.put(2, 3); b.put(7, 20); b.put(1, 1); b.put(2, 0); b.put(1, 0); b.put(7, 22)  # self teleports
b.put(8, 5)
for _ in range(5): b.put(1, 0)
packet(PLAYER_INFO, b.end(11, 2047, b''))

cycle("walking")

# REBUILD_NORMAL: the map moves two zones west (16 tiles); the local player keeps its world tile.
# LoginManager.loadRegion shifts every entity and sets game state 25; the next cycle's
# LoginManager.rebuildMap loads the 3x2 regions around zone 404,406 (no XTEA keys in this cache)
cycle("rebuild")
regions = len(range((404 - 6) // 8, (404 + 6) // 8 + 1)) * len(range((406 - 6) // 8, (406 + 6) // 8 + 1))
packet(REBUILD_NORMAL, p2add(22 + 16) + bytes(16 * regions) + p1sub(0) + p2(404) + p2add(406) + p2add(20))

cycle("rebuilt")

cycle("settled")

# public chat (player mask 0x80, Huffman coded with the cache's table): the local player, player 1
# in colour with an effect, player 2 as an admin; player 6 takes the name of someone on the ignore
# list, so its message in the next cycle is dropped
cycle("chat")
b = Bits()
b.put(1, 1); b.put(2, 0)
b.put(8, 5)
b.put(1, 1); b.put(2, 0)                                      # 1
b.put(1, 1); b.put(2, 0)                                      # 2
b.put(1, 0)                                                   # 3
b.put(1, 0)                                                   # 5
b.put(1, 1); b.put(2, 0)                                      # 6
ext = (ext_flags(0x80, 0x10) + public_chat("hello from the port. how are you?")
       + ext_flags(0x80, 0x10) + public_chat("wave2: shake!", colour=3, effect=2)
       + ext_flags(0x80, 0x10) + public_chat("Server restart soon", rights=2)
       + ext_flags(0x04, 0x10) + appearance("bot42", npc=41))
packet(PLAYER_INFO, b.end(11, 2047, ext))

cycle("ignored")
b = Bits()
b.put(1, 0)
b.put(8, 5)
for _ in range(4): b.put(1, 0)
b.put(1, 1); b.put(2, 0)                                      # 6
ext = ext_flags(0x80, 0x10) + public_chat("buy gold now")
packet(PLAYER_INFO, b.end(11, 2047, ext))


def message_id(n): return p2(n >> 24) + p3(n & 0xFFFFFF)  # top (g2) and bottom (g3) of the id


# private and clan messages, Huffman coded straight after the header (not reversed). A message id
# seen in the last 100 is dropped; so is a sender on the ignore list unless their rights are above 1
cycle("messages")
packet(MESSAGE_PRIVATE, p8(base37("bob")) + message_id(1) + p1(0) + huffman("are you there?"))
packet(MESSAGE_PRIVATE, p8(base37("bob")) + message_id(1) + p1(0) + huffman("are you there?"))
packet(MESSAGE_PRIVATE, p8(base37("spammer")) + message_id(2) + p1(0) + huffman("cheap gold"))
packet(MESSAGE_PRIVATE, p8(base37("spammer")) + message_id(3) + p1(2) + huffman("this is staff"))
packet(MESSAGE_PRIVATE_ECHO, p8(base37("alice")) + huffman("see you at the bank"))
packet(MESSAGE_CLANCHANNEL, p8(base37("zed")) + p1(0) + p8(base37("lumbridge")) + message_id(1 << 30 | 4) + p1(1)
       + huffman("clan meeting at noon"))

# quick chat: a phrase id, then each dynamic value in its command's size
# (QuickChatPhraseType.DYNAMIC_COMMAND_DECODE_BYTES). Phrases of the 530 cache: 3 "Race you!";
# 8 "My Attack level is <level>." (command 4, one byte); 2 "Let's go to Agility course: <enum>?"
# (command 0, two bytes). In public chat (mask 0x80) bit 0x8000 of the colour word marks it.
cycle("quickchat")
b = Bits()
b.put(1, 1); b.put(2, 0)
b.put(8, 5)
b.put(1, 1); b.put(2, 0)                                      # 1
for _ in range(4): b.put(1, 0)
qc = p2(8) + p1(42)
ext = (ext_flags(0x80, 0x10) + ip2(0x8000) + p1(0) + p1(2) + p2(3)[::-1]
       + ext_flags(0x80, 0x10) + ip2(0x8000) + p1(0) + p1(len(qc)) + qc[::-1])
packet(PLAYER_INFO, b.end(11, 2047, ext))
packet(MESSAGE_QUICKCHAT_PRIVATE, p8(base37("bob")) + message_id(5) + p1(0) + p2(2) + p2(1))
packet(MESSAGE_QUICKCHAT_PRIVATE, p8(base37("bob")) + message_id(6) + p1(2) + p2(8) + p1(99))
packet(MESSAGE_QUICKCHAT_PRIVATE_ECHO, p8(base37("alice")) + p2(3))

# REBUILD_REGION: a dynamic map (an instance) of 13x13 chunks per level, each copied from a source
# chunk (level, chunk x, chunk y, rotation) or left empty. The zone moves one east-west step
# (405,406: 8 tiles), so the entities stay inside the 104x104 area; the local player keeps its tile.
# Level 0 copies the chunks the static map had, with a rotated 3x3 block and an empty top row;
# level 1 takes the castle's upper floor in two columns.
def build_area():
    chunks = {}
    for x in range(13):
        for y in range(12):
            rot = (x + y) % 4 if 7 <= x <= 9 and 2 <= y <= 4 else 0
            chunks[0, x, y] = (0, 399 + x, 400 + y, rot)
    for x in (1, 2):
        for y in range(4):
            chunks[1, x, y] = (1, 399 + x, 400 + y, 0)
    return chunks


cycle("instance")
area = build_area()
b = Bits()
for level in range(4):
    for x in range(13):
        for y in range(13):
            c = area.get((level, x, y))
            if c is None:
                b.put(1, 0)
            else:
                b.put(1, 1)
                b.put(26, c[0] << 24 | c[1] << 14 | c[2] << 3 | c[3] << 1)
b.bits += [0] * ((-len(b.bits)) % 8)
bits = bytes(int(''.join(map(str, b.bits[i:i + 8])), 2) for i in range(0, len(b.bits), 8))
regions = {(c[1] // 8, c[2] // 8) for c in area.values()}
packet(REBUILD_REGION, ip2add(30) + ip2add(405) + p1sub(0) + ip2add(20) + bits + bytes(16 * len(regions)) + p2(406))

cycle("instanced")

cycle("instance-settled")

# sounds: a sound effect (SoundPlayer.play) and an area sound next to the local player (local tile
# 30,20 = chunk 24,16 + 6,4); a song (archive 6), then a jingle (archive 11) that interrupts it and
# lets SoundPlayer.loop bring the song back when it ends
cycle("sounds")
packet(SYNTH_SOUND, p2(2) + p1(255) + p2(0))
packet(UPDATE_ZONE_PARTIAL_ENCLOSED, p1add(16) + p1sub(24) + p1(SOUND_AREA) + p1(6 << 4 | 4) + p2(4) + p1(3 << 4 | 1) + p1(0))
packet(MIDI_SONG, ip2add(1))

for i in range(3):
    cycle("song%d" % i)
packet(MIDI_JINGLE, ip3(0) + ip2(0))

for i in range(3):
    cycle("jingle%d" % i)

# 60 s pass (jingle 0 is 40-60 s long): it ends, and SoundPlayer.loop (in Protocol.loop) plays the song again
cycle("jingle-end")
listen(3000)
for i in range(3):
    cycle("song-back%d" % i)

# LOGOUT: LoginManager.processLogout closes the socket, clears the scene, every player and NPC,
# the caches and the varps, and puts the login screen up (game state 10); the next cycle draws it
cycle("logout")
packet(LOGOUT, b'')

cycle("login-screen")
signlink()

# The login handshake (LoginManager.loop), back in as Bx02q. The oracles run startLogin; step 1 asks
# the SignLink for a socket, which the stand-in answers in the next cycle with one on the server
# stream. Step 2 then sends 14 and the name hash and reads the response 0. Step 3 reads the server
# key and sends the login block, RSA-encrypted with the client's own keys (Math.random, seeded by
# the oracles); step 4 reads the reply, step 8 the 14-byte account block and step 9 the first
# packet, REBUILD_NORMAL, which LoginManager.loop reads itself (no ISAAC in this build: the opcode
# is plain). The map is built in the next cycle, then PLAYER_INFO teleports the player in.
# Three refused logins first (each goes back to step 0 and closes its socket): invalid
# credentials (3), a hop away from this world (21, then the wait in units of a minute less 3) and
# a disallowed login (29, then the reason)
for name, password, key, reply in [("invalid", "wrong", 0x1111111111111111, p1(3)),
                                  ("hop", "hunter2", 0x2222222222222222, p1(21) + p1(2)),
                                  ("disallowed", "hunter2", 0x3333333333333333, p1(29) + p1(5))]:
    cycle("login-" + name)
    login("Bx02q", password)
    raw(p1(0) + p8(key) + reply)
    cycle("login-%s-socket" % name)

# Reply 23 (try again): the client closes the socket and starts over at step 1 (once), and the
# second handshake gets through to the reply
cycle("login")
login("Bx02q", "hunter2")
raw(p1(0) + p8(0x4444444444444444) + p1(23))
cycle("login-socket")
cycle("login-retry")
raw(p1(0) + p8(0x0123456789ABCDEF))
cycle("login-retry-socket")

cycle("login-reply")
regions = len(range((406 - 6) // 8, (406 + 6) // 8 + 1)) ** 2
rebuild = p2add(46) + bytes(16 * regions) + p1sub(0) + p2(406) + p2add(406) + p2add(44)
# staff level 2, no black marks, not underage, no consents, no map quick chat, no mouse recorder,
# player index 7, member, members map
raw(p1(2) + bytes([2, 0, 0, 0, 0, 0, 0]) + p2(7) + bytes([1, 1]) + p1(REBUILD_NORMAL) + p2(len(rebuild)) + rebuild)

cycle("login-built")
# the server opens the game frame (resetGameSessionState closed every interface)
packet(IF_OPENSUB, ip2add(548) + p1add(0) + ip2add(tracknum()))

cycle("logged-in")
b = Bits()
b.put(1, 1); b.put(2, 3); b.put(7, 44); b.put(1, 1); b.put(2, 0); b.put(1, 1); b.put(7, 46)  # teleport, appearance
b.put(8, 0)
packet(PLAYER_INFO, b.end(11, 2047, ext_flags(0x04, 0x10) + appearance("Bx02q")))

cycle("logged-in2")

# The account logged in as staff (level 2): a ctrl+shift click on the minimap teleports
# (Cheat.teleport, then Cheat.execute sends the ::tele command)
cycle("tele-hover")
mouse(640, 90, keys=CTRL | SHIFT)
cycle("tele-click")
mouse(640, 90, 1, 1, keys=CTRL | SHIFT)
cycle("tele-walk")  # the minimap acts on the click a cycle later (Protocol.loop's minimap walk)
mouse(640, 90, keys=CTRL | SHIFT)
cycle("tele-done")
mouse(640, 90)

# The SignLink's packets. LAST_LOGIN_INFO asks it for the reverse DNS of the address the player
# last logged in from; SET_SETTINGS_STRING keeps the settings (there is no applet to set the cookie
# in); URL_OPEN asks it to open a URL in the browser (on Windows, with no applet frame); and a
# reflection check asks for fields and methods by class and name. The deob finds no class by an
# obfuscated name ("client": -1, ClassNotFoundException, also for an argument's class), and its
# SignLink will not reflect on the JDK's classes (field -5, method -6); an entry of a type the
# client does not know gets no request and fails when answered (-19, a NullPointerException).
reflect = (p1(7) + p4(0x1234ABCD)
           + p1(0) + pjstr("client") + pjstr("a")
           + p1(1) + pjstr("java.lang.Integer") + pjstr("MAX_VALUE") + p4(5)
           + p1(2) + pjstr("java.lang.String") + pjstr("value")
           + p1(3) + pjstr("java.lang.Runtime") + pjstr("exit") + p1(1) + pjstr("I") + p4(4) + p4(0)
           + p1(4) + pjstr("client") + pjstr("b") + p1(1) + pjstr("I")
           + p1(4) + pjstr("java.lang.Thread") + pjstr("sleep") + p1(1) + pjstr("nope.Missing")
           + p1(9))
cycle("signlink")
packet(LAST_LOGIN_INFO, imp4(0x7F000001))
packet(SET_SETTINGS_STRING, pjstr("oracle-settings"))
packet(URL_OPEN, b"http://example.com/news")
packet(REFLECTION_CHEAT_CHECK, reflect)
# the requests are answered: Protocol.loop sees the URL opened, and ReflectionCheck.loop sends the
# answer (packet 163)
cycle("signlink-answered")
# a URL that fails to open: Protocol.loop hands it to ScriptRunner.openUrl, which (with no applet)
# does nothing
cycle("signlink-url")
packet(URL_OPEN, b"https://example.com/fail")
cycle("signlink-failed")

# A lost connection: Protocol.readPacket catches the read's IOException and handleConnectionLost
# keeps the socket aside and sets game state 40. client.mainLoop then runs LoginManager.loop, which
# logs in again over a new socket (login type 18, a reconnection); reply 15 means the session is
# still there, and LoginManager.reconnect goes back to game state 30 with the scene kept (and
# closes the old socket). The server's packets then arrive over the new socket.
cycle("drop")
drop()
cycle("reconnect")
raw(p1(0) + p8(0x5555555555555555) + p1(15))
cycle("reconnect-socket")
cycle("reconnected")
packet(MESSAGE_GAME, pjstr("Connection restored."))

# The world list and a world hop, from the login screen. WorldList.fetch opens a socket through the
# SignLink, sends 255 and its checksum, reads 0, the length and the list: two worlds (1 and 2) in
# one country, then their player counts. A login with no world chosen then asks the world list
# server first (LoginManager.loopAuto): it sends the hop block, reads 101 and the world to use (2).
# WorldList.hopWorld takes that world's hostname, and the login goes on there.
def jstr2(text): return b'\0' + text.encode('latin-1') + b'\0'
worlds = (p1(1) + p1(1)                                      # version, has worlds
          + psmarts(1) + psmarts(0) + jstr2("Oracle")        # one country: flag, name
          + psmarts(1) + psmarts(2) + psmarts(2)             # min id, max id, count
          + psmarts(0) + p1(0) + p4(0) + jstr2("Trade") + jstr2("world1.oracle")
          + psmarts(1) + p1(0) + p4(1) + jstr2("Members") + jstr2("world2.oracle")
          + p4(0x0BADF00D)                                   # checksum
          + psmarts(0) + p2(25) + psmarts(1) + p2(65535))    # players: 25 on world 1, world 2 offline
cycle("logout2")
packet(LOGOUT, b'')
cycle("login-screen2")
cycle("worldlist")
worldlist()
raw(p1(0) + p2(len(worlds)) + worlds)
cycle("worldlist-socket")
worldlist()
# The hop block overflows: startLogin RSA-encrypts it into a 128-byte Buffer, and the 1024-bit key
# makes 129 bytes, so it throws (in the Java client too). hopStep is already 1, so loopAuto goes on
# in the next cycles and sends what is left in Protocol.outboundBuffer (the world list request);
# the server's answer still takes the client to world 2, and the login there gets through.
cycle("hop")
login("Bx02q", "hunter2", hop=True)
raw(p1(101) + p2(2))
cycle("hop-request")
raw(p1(0) + p8(0x6666666666666666))
cycle("hop-answer")
cycle("hop-login")
raw(p1(2) + bytes([2, 0, 0, 0, 0, 0, 0]) + p2(7) + bytes([1, 1]) + p1(REBUILD_NORMAL) + p2(len(rebuild)) + rebuild)
cycle("hop-built")
packet(IF_OPENSUB, ip2add(548) + p1add(0) + ip2add(tracknum()))

# A server that stops answering: LoginManager.loop gives up on a socket after 2000 loops with no
# answer, closes it and tries the other port (once); the second time the reply is -5 (no
# response from the server). The server sends the handshake's first byte (step 2 reads it
# blocking, with no loop count) and never the key, so step 3 waits.
cycle("logout3")
packet(LOGOUT, b'')
cycle("login-screen3")
cycle("timeout")
login("Bx02q", "hunter2")
raw(p1(0))
cycle("timeout-socket")
stall(2000)
cycle("timeout-other-port")
raw(p1(0))
stall(2000)
cycle("timeout-done")

# The same for the world list server a hop asks (LoginManager.loopAuto): 1500 loops, the other
# port, then -5. startLogin throws (the hop block overflows, see "hop"), so loopAuto asks for the
# socket in the next cycle, and the first 1500 loops wait for the SignLink's answer. On the other
# port the server answers 101 (read blocking) and never the world, so step 3 waits.
cycle("hop-timeout")
login("Bx02q", "hunter2", hop=True)
cycle("hop-timeout-request")
stall(1500)
cycle("hop-timeout-other-port")
raw(p1(101))
stall(1500)
cycle("hop-timeout-done")

out = os.path.join(ROOT, 'tests', 'data', 'protocol530.txt')
os.makedirs(os.path.dirname(out), exist_ok=True)
with open(out, 'w', newline='\n') as f:
    f.write('# Generated by tools/java-oracle/protocol-stream.py; do not edit.\n')
    for label, packets in cycles:
        f.write('cycle %s\n' % label)
        for opcode, payload in packets:
            if opcode == 'raw':
                f.write('raw %s\n' % payload.hex())
            elif opcode == 'login':
                f.write('login %s\n' % payload)
            elif opcode == 'mouse':
                f.write('mouse %s\n' % payload)
            elif opcode == 'worldlist':
                f.write('worldlist\n')
            elif opcode == 'drop':
                f.write('drop\n')
            elif opcode == 'stall':
                f.write('stall %s\n' % payload)
            elif opcode == 'listen':
                f.write('listen %s\n' % payload)
            elif opcode == 'signlink':
                f.write('signlink\n')
            elif opcode == 'type':
                f.write('type %s\n' % payload.hex())
            else:
                f.write('packet %d %s\n' % (opcode, payload.hex()))
print('wrote', os.path.normpath(out), sum(len(p) for _, p in cycles), 'packets')
