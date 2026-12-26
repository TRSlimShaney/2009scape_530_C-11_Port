// What asset_dump.inc defines.
static void dump_RawModel(std::string& s, const rt4::Ref<rt4::RawModel>& o);
inline void fmt(std::string& s, const rt4::Ref<rt4::RawModel>& o) { if (o == nullptr) { s += "null"; return; } s += '{'; dump_RawModel(s, o); s += '}'; }
static void dump_AnimFrameset(std::string& s, const rt4::Ref<rt4::AnimFrameset>& o);
inline void fmt(std::string& s, const rt4::Ref<rt4::AnimFrameset>& o) { if (o == nullptr) { s += "null"; return; } s += '{'; dump_AnimFrameset(s, o); s += '}'; }
static void dump_AnimFrame(std::string& s, const rt4::Ref<rt4::AnimFrame>& o);
inline void fmt(std::string& s, const rt4::Ref<rt4::AnimFrame>& o) { if (o == nullptr) { s += "null"; return; } s += '{'; dump_AnimFrame(s, o); s += '}'; }
static void dump_AnimBase(std::string& s, const rt4::Ref<rt4::AnimBase>& o);
inline void fmt(std::string& s, const rt4::Ref<rt4::AnimBase>& o) { if (o == nullptr) { s += "null"; return; } std::string t; dump_AnimBase(t, o); s += "{h:" + std::to_string((long long)fnvString(t)) + "}"; }
static void dump_SoftwareSprite(std::string& s, const rt4::Ref<rt4::SoftwareSprite>& o);
inline void fmt(std::string& s, const rt4::Ref<rt4::SoftwareSprite>& o) { if (o == nullptr) { s += "null"; return; } s += '{'; dump_SoftwareSprite(s, o); s += '}'; }
static void dump_SoftwareIndexedSprite(std::string& s, const rt4::Ref<rt4::SoftwareIndexedSprite>& o);
inline void fmt(std::string& s, const rt4::Ref<rt4::SoftwareIndexedSprite>& o) { if (o == nullptr) { s += "null"; return; } s += '{'; dump_SoftwareIndexedSprite(s, o); s += '}'; }
