"""Writes tests/data/protocol530.txt: the server packet stream the protocol oracle feeds to both clients.

    python tools/java-oracle/protocol-stream.py

Each `cycle` line starts a client cycle (Protocol.loop); each `packet <opcode> <hex payload>` line is one
server packet without its framing (the oracles add the opcode byte and, for variable-length packets,
the size, from Protocol.PACKET_LENGTHS). The payloads are encoded as the 530 client decodes them in
Protocol.readPacketInternal and readZonePacket. Local tiles refer to the Lumbridge pass of
SceneOracle (the local player stands on local tile 21,16; NPC slots 0-8; player slots 1-4).
"""
import os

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
UPDATE_FRIENDLIST, FRIENDLIST_LOADED, UPDATE_IGNORELIST, JOIN_CLAN_CHAT, UPDATE_CLAN = 62, 197, 126, 55, 196
RESET_ANIMS, FORCE_VARP_REFRESH, TELEPORT_LOCAL_PLAYER = 131, 128, 13

cycles = []
track = [0]


def cycle(label):
    cycles.append((label, []))


def packet(opcode, payload):
    cycles[-1][1].append((opcode, payload))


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

cycle("resizable")
packet(IF_OPENSUB, ip2add(746) + p1add(0) + ip2add(tracknum()))

out = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tests', 'data', 'protocol530.txt')
os.makedirs(os.path.dirname(out), exist_ok=True)
with open(out, 'w', newline='\n') as f:
    f.write('# Generated by tools/java-oracle/protocol-stream.py; do not edit.\n')
    for label, packets in cycles:
        f.write('cycle %s\n' % label)
        for opcode, payload in packets:
            f.write('packet %d %s\n' % (opcode, payload.hex()))
print('wrote', os.path.normpath(out), sum(len(p) for _, p in cycles), 'packets')
