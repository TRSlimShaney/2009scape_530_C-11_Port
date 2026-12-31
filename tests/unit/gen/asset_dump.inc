// The fields of models and animations, as tools/java-oracle/AssetOracle.java prints them.

static void dump_AnimFrameset(std::string& s, const rt4::Ref<rt4::AnimFrameset>& o) {
    s += "frames="; { rt4::UniqueArray<rt4::Ref<rt4::AnimFrame>> frames(o->length()); for (int i = 0; i < frames.length(); i++) frames[i] = o->frame(i); fmt(s, frames); }
}

// Changed by hand: an AnimFrame and an AnimBase are lists of structs now, and not an array for each member.
template <typename T, typename List, typename Get>
static rt4::Array<T> column(const List& list, int count, Get get) {
    rt4::Array<T> values(count);
    for (int i = 0; i < count; i++) values[i] = get(list[i]);
    return values;
}

static void dump_AnimFrame(std::string& s, const rt4::Ref<rt4::AnimFrame>& o) {
    typedef rt4::AnimFrame::Move Move;
    const int length = (int)o->moves.size();
    s += "base="; fmt(s, o->base);
    s += " flags="; fmt(s, column<int8_t>(o->moves, length, [](const Move& m) { return m.flags; }));
    s += " indices="; fmt(s, column<int16_t>(o->moves, length, [](const Move& m) { return m.group; }));
    s += " length="; fmt(s, length);
    s += " prevOriginIndices="; fmt(s, column<int16_t>(o->moves, length, [](const Move& m) { return m.origin; }));
    s += " transformsAlpha="; fmt(s, o->changesAlpha);
    s += " transformsColor="; fmt(s, o->changesColors);
    s += " x="; fmt(s, column<int16_t>(o->moves, length, [](const Move& m) { return m.x; }));
    s += " y="; fmt(s, column<int16_t>(o->moves, length, [](const Move& m) { return m.y; }));
    s += " z="; fmt(s, column<int16_t>(o->moves, length, [](const Move& m) { return m.z; }));
}

static void dump_AnimBase(std::string& s, const rt4::Ref<rt4::AnimBase>& o) {
    typedef rt4::AnimBase::Group Group;
    const int length = o->groups.length();
    s += "bones="; fmt(s, column<rt4::Array<int>>(o->groups, length, [](const Group& g) { rt4::Array<int> bones(g.bones.length()); std::copy(g.bones.begin(), g.bones.end(), bones.begin()); return bones; }));
    s += " id="; fmt(s, o->id);
    s += " parts="; fmt(s, column<int>(o->groups, length, [](const Group& g) { return g.parts; }));
    s += " shadow="; fmt(s, column<bool>(o->groups, length, [](const Group& g) { return g.movesShadow; }));
    s += " transforms="; fmt(s, length);
    s += " types="; fmt(s, column<int>(o->groups, length, [](const Group& g) { return g.type; }));
}

static void dump_SoftwareSprite(std::string& s, const rt4::Ref<rt4::SoftwareSprite>& o) {
    s += "height="; fmt(s, o->height);
    s += " innerHeight="; fmt(s, o->innerHeight);
    s += " innerWidth="; fmt(s, o->innerWidth);
    s += " pixels="; fmt(s, o->pixels);
    s += " width="; fmt(s, o->width);
    s += " xOffset="; fmt(s, o->xOffset);
    s += " yOffset="; fmt(s, o->yOffset);
}

static void dump_SoftwareIndexedSprite(std::string& s, const rt4::Ref<rt4::SoftwareIndexedSprite>& o) {
    s += "height="; fmt(s, o->height);
    s += " innerHeight="; fmt(s, o->innerHeight);
    s += " innerWidth="; fmt(s, o->innerWidth);
    s += " pallet="; fmt(s, o->palette);
    s += " pixels="; fmt(s, o->pixels);
    s += " width="; fmt(s, o->width);
    s += " xOffset="; fmt(s, o->xOffset);
    s += " yOffset="; fmt(s, o->yOffset);
}
