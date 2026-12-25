# Porting status

One row per Java class (PORTING_PLAN.md section 5). `java2cpp` created this file once and never rewrites it.
Columns: skeleton generated, bodies (translated / total callables at generation), compiles, tested against the oracle, reviewed.
"N/M fn" in the Tested column: N of the class's M functions run in the oracle tests (counted by name, so overloads count once;
measured by `tools/func-coverage.py`, see the verification notes). A function that runs is not always checked: its effect
reaches the goldens only if the oracle digests it.

| Class | Skeleton | Bodies | Compiles | Tested | Reviewed |
|---|---|---|---|---|---|
| AbstractWorld | yes | 6/6 | yes | 1/5 fn |  |
| AnimBase | yes | 2/2 | yes | 1/1 fn |  |
| AnimFrame | yes | 3/3 | yes | 2/2 fn |  |
| AnimFrameset | yes | 5/5 | yes | 4/4 fn |  |
| AreaSound | yes | 3/3 | yes | 2/2 fn |  |
| AreaSoundManager | yes | 11/11 | yes | 5/7 fn |  |
| ArrayUtils | yes | 21/21 | yes | 7/8 fn |  |
| AttachLocRequest | yes | 5/5 | yes | 2/4 fn |  |
| AudioChannel | yes | 19/19 | yes | 1/17 fn |  |
| AudioSource | yes | 1/1 | yes |  |  |
| AudioThread | yes | 3/3 | yes |  |  |
| BasType | yes | 6/6 | yes | 4/4 fn |  |
| BasTypeList | yes | 8/8 | yes | 4/7 fn |  |
| Base37 | yes | 4/4 | yes | yes |  |
| BrokenInputStream | yes | 3/3 | yes |  |  |
| BrokenOutputStream | yes | 3/3 | yes |  |  |
| BrowserControl | yes | 5/5 | yes | 1/3 fn | yes |
| Buffer | yes | 66/66 | yes | yes |  |
| BufferedFile | yes | 11/11 | yes | yes |  |
| BufferedImageFrameBuffer | yes | 5/5 | yes |  |  |
| BufferedSocket | yes | 11/11 | yes | yes |  |
| ByteArray | yes | 5/5 | yes | yes |  |
| ByteArrayNode | yes | 2/2 | yes | 1/1 fn |  |
| ByteArrayNodeSecondary | yes | 2/2 | yes | 1/1 fn |  |
| Bzip2DState | yes | 2/2 | yes | yes |  |
| Bzip2Decompressor | yes | 11/11 | yes | yes |  |
| Cache | yes | 7/7 | yes | yes |  |
| Camera | yes | 12/12 | yes | 7/11 fn |  |
| ChangeLocRequest | yes | 8/8 | yes | 7/7 fn |  |
| CharUtils | yes | 8/8 | yes | 1/7 fn |  |
| Chat | yes | 6/6 | yes | 3/4 fn |  |
| Cheat | yes | 6/6 | yes | 4/5 fn |  |
| ClanChat | yes | 5/5 | yes |  |  |
| ClanMember | yes | 2/2 | yes | 1/1 fn |  |
| ClientProt | yes | 8/8 | yes | 4/7 fn |  |
| ClientScript | yes | 2/2 | yes | 1/1 fn |  |
| ClientScriptList | yes | 4/4 | yes | 3/4 fn |  |
| CollisionMap | yes | 18/18 | yes | 10/17 fn |  |
| ColorImageCache | yes | 6/6 | yes | 5/5 fn |  |
| ColorImageCacheEntry | yes | 2/2 | yes | 1/1 fn |  |
| ColorUtils | yes | 12/12 | yes | 9/11 fn |  |
| Component | yes | 18/18 | yes | 14/17 fn |  |
| ComponentPointer | yes | 2/2 | yes | 1/1 fn |  |
| CreateManager | yes | 6/6 | yes |  |  |
| Cross | yes | 2/2 | yes |  |  |
| Cs1ScriptRunner | yes | 17/17 | yes | 11/16 fn |  |
| CursorManager | yes | 5/5 | yes | test_platform |  |
| CursorType | yes | 5/5 | yes |  |  |
| CursorTypeList | yes | 8/8 | yes | 3/7 fn |  |
| DateUtil | yes | 4/4 | yes | 1/3 fn |  |
| DeadClass | yes | 3/3 | yes | 1/2 fn |  |
| DelayedStateChange | yes | 36/36 | yes | yes |  |
| DirectByteArray | yes | 4/4 | yes | yes |  |
| DisplayMode | yes | 9/9 | yes | 3/7 fn |  |
| Entity | yes | 5/5 | yes | 2/4 fn |  |
| EnumStringEntry | yes | 2/2 | yes |  |  |
| EnumType | yes | 11/11 | yes | 5/8 fn |  |
| EnumTypeList | yes | 7/7 | yes | 5/6 fn |  |
| Environment | yes | 3/3 | yes | 1/1 fn |  |
| Equipment | yes | 3/3 | yes | 1/2 fn |  |
| FileOnDisk | yes | 9/9 | yes | yes |  |
| Find | yes | 6/6 | yes |  |  |
| Flames | yes | 10/10 | yes | 3/9 fn |  |
| FloType | yes | 5/5 | yes | 3/3 fn |  |
| FloTypeList | yes | 8/8 | yes | 4/7 fn |  |
| FluType | yes | 5/5 | yes | 3/3 fn |  |
| FluTypeList | yes | 8/8 | yes | 4/7 fn |  |
| FogManager | yes | 18/18 | yes | 15/16 fn |  |
| Font | yes | 31/31 | yes | 25/28 fn |  |
| FontMetricsList | yes | 4/4 | yes | 2/3 fn |  |
| Fonts | yes | 6/6 | yes | 2/5 fn |  |
| FractalNoiseGenerator | yes | 6/6 | yes | 4/5 fn |  |
| FractalNoiseTexture | yes | 4/4 | yes | 3/3 fn |  |
| FrameBuffer | yes | 4/4 | yes | 2/3 fn |  |
| FriendsList | yes | 8/8 | yes | 2/7 fn |  |
| FullScreenManager | yes | 6/6 | yes | test_platform |  |
| GameCanvas | yes | 4/4 | yes |  |  |
| GameShell | yes | 43/43 | yes | 9/50 fn |  |
| GlAlphaSprite | yes | 3/3 | yes | 2/2 fn |  |
| GlBoundingBox | yes | 2/2 | yes | 1/1 fn |  |
| GlBuffer | yes | 2/2 | yes | 1/1 fn |  |
| GlCleaner | yes | 9/9 | yes | 5/8 fn |  |
| GlFont | yes | 9/9 | yes | 7/8 fn |  |
| GlIndexedSprite | yes | 8/8 | yes | 6/7 fn |  |
| GlModel | yes | 61/61 | yes | 56/59 fn |  |
| GlModelRecoloring | yes | 2/2 | yes | 1/1 fn |  |
| GlRaster | yes | 15/15 | yes | 13/14 fn |  |
| GlRenderer | yes | 45/45 | yes | 38/45 fn |  |
| GlSolidColorTexture | yes | 4/4 | yes |  |  |
| GlSprite | yes | 21/21 | yes | 15/17 fn |  |
| GlTexture | yes | 8/8 | yes | 7/7 fn |  |
| GlTile | yes | 8/8 | yes | 6/7 fn |  |
| GlVertexBufferObject | yes | 9/9 | yes | yes |  |
| GlobalConfig | yes | 3/3 | yes | 1/2 fn |  |
| GlobalJsonConfig | yes | 3/3 | yes |  |  |
| GoSubFrame | yes | 2/2 | yes | 1/1 fn |  |
| GroundDecor | yes | 2/2 | yes | 1/1 fn |  |
| GzipDecompressor | yes | 4/4 | yes | yes |  |
| HardReferenceNode | yes | 4/4 | yes | 3/3 fn |  |
| HashTable | yes | 11/11 | yes | yes |  |
| HashTableIterator | yes | 4/4 | yes | yes |  |
| HintArrowManager | yes | 7/7 | yes | 2/6 fn |  |
| HitBarList | yes | 3/3 | yes | 1/2 fn |  |
| HookRequest | yes | 2/2 | yes | 1/1 fn |  |
| HuffmanCodec | yes | 4/4 | yes | 2/3 fn |  |
| IdkType | yes | 8/8 | yes | 6/6 fn |  |
| IdkTypeList | yes | 8/8 | yes | 4/7 fn |  |
| IgnoreList | yes | 6/6 | yes | 2/5 fn |  |
| ImageProducerFrameBuffer | yes | 13/13 | yes |  |  |
| IndexedSprite | yes | 2/2 | yes | 1/1 fn |  |
| IntHashTable | yes | 3/3 | yes | yes |  |
| IntNode | yes | 3/3 | yes | 1/1 fn |  |
| IntUtils | yes | 9/9 | yes | 6/8 fn |  |
| InterfaceList | yes | 41/41 | yes | 35/39 fn |  |
| Inv | yes | 15/15 | yes | 12/14 fn |  |
| InvType | yes | 4/4 | yes | 2/2 fn |  |
| InvTypeList | yes | 5/5 | yes | 3/4 fn |  |
| IsaacRandom | yes | 5/5 | yes | yes |  |
| JagString | yes | 67/67 | yes | yes |  |
| JavaAudioChannel | yes | 8/8 | yes |  |  |
| JavaMouseWheel | yes | 6/6 | yes |  |  |
| Js5 | yes | 32/32 | yes | yes |  |
| Js5CacheQueue | yes | 8/8 | yes |  |  |
| Js5CacheRequest | yes | 4/4 | yes |  |  |
| Js5CachedResourceProvider | yes | 15/15 | yes | 1/14 fn |  |
| Js5Compression | yes | 4/4 | yes | yes |  |
| Js5GlTextureProvider | yes | 21/21 | yes | 18/20 fn |  |
| Js5Index | yes | 3/3 | yes | yes |  |
| Js5MasterIndex | yes | 6/6 | yes |  |  |
| Js5NetQueue | yes | 15/15 | yes | 3/14 fn |  |
| Js5NetRequest | yes | 4/4 | yes |  |  |
| Js5QuickChatCommandDecoder | yes | 3/3 | yes | 2/2 fn |  |
| Js5Request | yes | 2/2 | yes |  |  |
| Js5ResourceProvider | yes | 2/2 | yes | 1/1 fn |  |
| Keyboard | yes | 17/17 | yes | 5/17 fn |  |
| LangUtils | yes | 4/4 | yes | 1/3 fn |  |
| Light | yes | 8/8 | yes | 6/7 fn |  |
| LightMesh | yes | 7/7 | yes | 2/6 fn |  |
| LightType | yes | 4/4 | yes |  |  |
| LightTypeList | yes | 8/8 | yes | 3/7 fn |  |
| LightingManager | yes | 20/20 | yes | 16/19 fn |  |
| LinkedList | yes | 10/10 | yes | yes |  |
| LiquidMaterialRenderer | yes | 10/10 | yes | 9/9 fn |  |
| LoadingBar | yes | 3/3 | yes |  |  |
| LoadingBarAwt | yes | 4/4 | yes |  |  |
| Loc | yes | 12/12 | yes | 10/11 fn |  |
| LocEntity | yes | 2/2 | yes | 1/1 fn |  |
| LocType | yes | 16/16 | yes | 11/12 fn |  |
| LocTypeList | yes | 11/11 | yes | 7/10 fn |  |
| LocalizedText | yes | 6/6 | yes | 1/5 fn |  |
| LoginManager | yes | 25/25 | yes | 20/24 fn |  |
| LongNode | yes | 2/2 | yes | 1/1 fn |  |
| LruHashTable | yes | 7/7 | yes | yes |  |
| Map | yes | 5/5 | yes | 4/4 fn |  |
| MapChunk | yes | 3/3 | yes | 1/2 fn |  |
| MapElement | yes | 2/2 | yes | 1/1 fn |  |
| MapElementList | yes | 7/7 | yes | 4/6 fn |  |
| MapList | yes | 8/8 | yes | 3/7 fn |  |
| MapMarker | yes | 2/2 | yes | 1/1 fn |  |
| MaterialManager | yes | 14/14 | yes | 10/13 fn |  |
| MaterialRenderer | yes | 1/1 | yes | 1/1 fn |  |
| MathUtils | yes | 4/4 | yes | 1/3 fn |  |
| MidiDecoder | yes | 19/19 | yes | sound530 |  |
| MidiInstrument | yes | 6/6 | yes | sound530 |  |
| MidiNote | yes | 3/3 | yes | sound530 |  |
| MidiNoteStream | yes | 9/9 | yes | sound530 |  |
| MidiPcmStream | yes | 41/41 | yes | sound530 |  |
| MidiPlayer | yes | 11/11 | yes | 6/9 fn |  |
| MidiTrackState | yes | 2/2 | yes | sound530 |  |
| MillisTimer | yes | 5/5 | yes |  |  |
| MiniMap | yes | 12/12 | yes | 10/11 fn |  |
| MiniMenu | yes | 26/26 | yes | yes |  |
| MixerListener | yes | 2/2 | yes |  |  |
| MixerPcmStream | yes | 15/15 | yes | 4/14 fn |  |
| Model | yes | 11/11 | yes | 9/10 fn |  |
| MonochromeImageCache | yes | 7/7 | yes | 5/5 fn |  |
| MonochromeImageCacheEntry | yes | 2/2 | yes | 1/1 fn |  |
| MonotonicClock | yes | 3/3 | yes | 1/2 fn |  |
| Mouse | yes | 18/18 | yes | 4/17 fn |  |
| MouseRecorder | yes | 3/3 | yes | 1/2 fn |  |
| MouseWheel | yes | 3/3 | yes |  |  |
| MsiType | yes | 5/5 | yes | 4/4 fn |  |
| MsiTypeList | yes | 8/8 | yes | 4/7 fn |  |
| MusicPlayer | yes | 4/4 | yes | 2/3 fn |  |
| NanoTimer | yes | 5/5 | yes | 2/4 fn |  |
| Node | yes | 4/4 | yes | yes |  |
| Npc | yes | 10/10 | yes | 8/9 fn |  |
| NpcList | yes | 10/10 | yes | 7/9 fn |  |
| NpcType | yes | 13/13 | yes | 8/10 fn |  |
| NpcTypeList | yes | 12/12 | yes | 6/11 fn |  |
| ObjStack | yes | 5/5 | yes | 2/4 fn |  |
| ObjStackEntity | yes | 2/2 | yes | 1/1 fn |  |
| ObjStackNode | yes | 2/2 | yes | 1/1 fn |  |
| ObjType | yes | 19/19 | yes | 10/15 fn |  |
| ObjTypeList | yes | 13/13 | yes | 7/12 fn |  |
| Occluder | yes | 3/3 | yes | 2/2 fn |  |
| OverheadChat | yes | 4/4 | yes | 2/3 fn |  |
| Packet | yes | 11/11 | yes | 10/10 fn |  |
| ParamType | yes | 5/5 | yes | 3/3 fn |  |
| ParamTypeList | yes | 5/5 | yes | 3/4 fn |  |
| ParticleNode | yes | 2/2 | yes |  |  |
| ParticleSystem | yes | 6/6 | yes | 2/5 fn |  |
| PathFinder | yes | 8/8 | yes | 4/7 fn |  |
| PathingEntity | yes | 14/14 | yes | 11/13 fn |  |
| PcmResampler | yes | 6/6 | yes | 4/5 fn |  |
| PcmSound | yes | 4/4 | yes | 2/2 fn |  |
| PcmStream | yes | 4/4 | yes | 2/3 fn |  |
| PerlinNoise | yes | 7/7 | yes | 5/6 fn |  |
| PerlinNoiseGenerator | yes | 6/6 | yes | 5/5 fn |  |
| PlainTile | yes | 2/2 | yes | 1/1 fn |  |
| Player | yes | 21/21 | yes | 16/20 fn |  |
| PlayerAppearance | yes | 16/16 | yes | 9/15 fn |  |
| PlayerList | yes | 4/4 | yes | 2/3 fn |  |
| PlayerSkillXpTable | yes | 3/3 | yes | 1/2 fn |  |
| Preferences | yes | 10/10 | yes | 6/9 fn |  |
| PrivilegedRequest | yes | 2/2 | yes | 1/1 fn |  |
| ProjAnim | yes | 8/8 | yes | 7/7 fn |  |
| ProjAnimNode | yes | 2/2 | yes | 1/1 fn |  |
| Protocol | yes | 30/30 | yes | partly |  |
| QuickChatCatType | yes | 8/8 | yes | 4/6 fn |  |
| QuickChatCatTypeList | yes | 5/5 | yes | 3/4 fn |  |
| QuickChatCommandDecoder | yes | 1/1 | yes | 1/1 fn |  |
| QuickChatPhrase | yes | 2/2 | yes | 1/1 fn |  |
| QuickChatPhraseType | yes | 13/13 | yes | 6/11 fn |  |
| QuickChatPhraseTypeList | yes | 6/6 | yes | 4/5 fn |  |
| RandomUtils | yes | 4/4 | yes | 2/3 fn |  |
| Rasteriser | yes | 24/24 | yes | 21/22 fn |  |
| RawModel | yes | 42/42 | yes | 28/36 fn |  |
| ReferenceNode | yes | 2/2 | yes | 1/1 fn |  |
| ReferenceNodeFactory | yes | 4/4 | yes | 3/3 fn |  |
| ReflectionCheck | yes | 7/7 | yes | yes |  |
| RidgedNoiseGenerator | yes | 6/6 | yes | 4/5 fn |  |
| RidgedNoiseTexture | yes | 4/4 | yes | 3/3 fn |  |
| SceneGraph | yes | 81/81 | yes | 68/79 fn |  |
| Scenery | yes | 2/2 | yes | 1/1 fn |  |
| ScriptRunner | yes | 38/38 | yes | 25/34 fn |  |
| SecondaryHashTable | yes | 2/2 | yes | 1/1 fn |  |
| SecondaryLinkedList | yes | 9/9 | yes | yes |  |
| SecondaryNode | yes | 3/3 | yes | yes |  |
| SeqType | yes | 10/10 | yes | 11/11 fn |  |
| SeqTypeList | yes | 11/11 | yes | 7/10 fn |  |
| ServerActiveProperties | yes | 13/13 | yes | 10/11 fn |  |
| ServerProt | yes | 2/2 | yes |  |  |
| Shadow | yes | 6/6 | yes | 5/5 fn |  |
| ShadowManager | yes | 19/19 | yes | 15/18 fn |  |
| ShadowModelList | yes | 7/7 | yes | 3/6 fn |  |
| ShapedTile | yes | 3/3 | yes | 2/2 fn |  |
| SignLink | yes | 27/27 | yes | 9/24 fn |  |
| SignLinkAudioChannel | yes | 8/8 | yes |  |  |
| SlotAnimation | yes | 2/2 | yes | 1/1 fn |  |
| SoftLruHashTable | yes | 9/9 | yes | 6/8 fn |  |
| SoftReferenceNode | yes | 4/4 | yes |  |  |
| SoftReferenceNodeFactory | yes | 3/3 | yes | 1/2 fn |  |
| SoftwareAlphaSprite | yes | 17/17 | yes | 3/14 fn |  |
| SoftwareFont | yes | 10/10 | yes | 7/8 fn |  |
| SoftwareIndexedSprite | yes | 15/15 | yes | 10/13 fn |  |
| SoftwareModel | yes | 41/41 | yes | 35/38 fn |  |
| SoftwareRaster | yes | 26/26 | yes | 19/24 fn |  |
| SoftwareSprite | yes | 31/31 | yes | 25/27 fn |  |
| Song | yes | 5/5 | yes | sound530 |  |
| Sound | yes | 2/2 | yes | 1/1 fn |  |
| SoundBank | yes | 6/6 | yes | sound530 |  |
| SoundPcmStream | yes | 49/49 | yes | 21/46 fn |  |
| SoundPlayer | yes | 7/7 | yes | yes |  |
| SpecularMaterialRenderer | yes | 8/8 | yes | 7/7 fn |  |
| SpotAnim | yes | 7/7 | yes | 6/6 fn |  |
| SpotAnimNode | yes | 2/2 | yes | 1/1 fn |  |
| SpotAnimType | yes | 5/5 | yes | 3/3 fn |  |
| SpotAnimTypeList | yes | 10/10 | yes | 6/9 fn |  |
| Sprite | yes | 3/3 | yes | 2/2 fn |  |
| SpriteLoader | yes | 27/27 | yes | 20/24 fn |  |
| Sprites | yes | 8/8 | yes | 3/7 fn |  |
| StockMarketManager | yes | 3/3 | yes | 1/2 fn |  |
| StockMarketOffer | yes | 5/5 | yes | 1/3 fn |  |
| StringInterface | yes | 1/1 | yes | 1/1 fn |  |
| StringNode | yes | 3/3 | yes | yes |  |
| StringUtils | yes | 5/5 | yes | 2/4 fn |  |
| StructType | yes | 6/6 | yes | 3/3 fn |  |
| StructTypeList | yes | 5/5 | yes | 3/4 fn |  |
| SynthEnvelope | yes | 6/6 | yes | 5/5 fn |  |
| SynthFilter | yes | 8/8 | yes | 7/7 fn |  |
| SynthInstrument | yes | 6/6 | yes | 5/5 fn |  |
| SynthSound | yes | 6/6 | yes | 5/5 fn |  |
| Texture | yes | 10/10 | yes | 9/9 fn |  |
| TextureOp | yes | 13/13 | yes | 9/12 fn |  |
| TextureOpBarkPattern | yes | 6/6 | yes | 5/5 fn |  |
| TextureOpBinary | yes | 4/4 | yes |  |  |
| TextureOpBoxBlur | yes | 5/5 | yes | 3/4 fn |  |
| TextureOpBrickwork | yes | 6/6 | yes | 5/5 fn |  |
| TextureOpBumpMap | yes | 6/6 | yes | 5/5 fn |  |
| TextureOpClamp | yes | 5/5 | yes | 4/4 fn |  |
| TextureOpColorFill | yes | 6/6 | yes | 4/4 fn |  |
| TextureOpColorGradient | yes | 7/7 | yes | 5/6 fn |  |
| TextureOpColorMultiply | yes | 4/4 | yes |  |  |
| TextureOpColorReplace | yes | 4/4 | yes |  |  |
| TextureOpCombine | yes | 5/5 | yes | 4/4 fn |  |
| TextureOpCurve | yes | 8/8 | yes | 7/7 fn |  |
| TextureOpDiamond | yes | 4/4 | yes | 3/3 fn |  |
| TextureOpEmboss | yes | 4/4 | yes |  |  |
| TextureOpFlip | yes | 5/5 | yes | 4/4 fn |  |
| TextureOpHorizontalGradient | yes | 3/3 | yes | 2/2 fn |  |
| TextureOpHslAdjust | yes | 6/6 | yes | 5/5 fn |  |
| TextureOpInterpolate | yes | 5/5 | yes | 4/4 fn |  |
| TextureOpInvert | yes | 5/5 | yes | 4/4 fn |  |
| TextureOpKaleidoscope | yes | 6/6 | yes |  |  |
| TextureOpLineScatter | yes | 5/5 | yes | 4/4 fn |  |
| TextureOpMandelbrot | yes | 4/4 | yes |  |  |
| TextureOpMonochrome | yes | 3/3 | yes | 2/2 fn |  |
| TextureOpMonochromeFill | yes | 5/5 | yes | 3/3 fn |  |
| TextureOpNoise | yes | 4/4 | yes | 3/3 fn |  |
| TextureOpNormalMap | yes | 4/4 | yes |  |  |
| TextureOpPerlinNoise | yes | 8/8 | yes | 7/7 fn |  |
| TextureOpPolarDistort | yes | 6/6 | yes | 5/5 fn |  |
| TextureOpRange | yes | 6/6 | yes | 5/5 fn |  |
| TextureOpShape | yes | 2/2 | yes | 1/1 fn |  |
| TextureOpShapeBezier | yes | 9/9 | yes |  |  |
| TextureOpShapeEllipse | yes | 17/17 | yes |  |  |
| TextureOpShapeLine | yes | 22/22 | yes | 3/21 fn |  |
| TextureOpShapeRasterizer | yes | 11/11 | yes | 7/10 fn |  |
| TextureOpShapeRect | yes | 6/6 | yes | 3/5 fn |  |
| TextureOpSprite | yes | 7/7 | yes | 6/6 fn |  |
| TextureOpSquareGrid | yes | 4/4 | yes | 3/3 fn |  |
| TextureOpStripes | yes | 6/6 | yes | 5/5 fn |  |
| TextureOpTexture | yes | 7/7 | yes | 6/6 fn |  |
| TextureOpTile | yes | 5/5 | yes | 3/4 fn |  |
| TextureOpTiledSprite | yes | 3/3 | yes |  |  |
| TextureOpVerticalGradient | yes | 3/3 | yes | 2/2 fn |  |
| TextureOpVoronoi | yes | 8/8 | yes | 7/7 fn |  |
| TextureOpWaveInterference | yes | 7/7 | yes |  |  |
| TextureOpWaveform | yes | 5/5 | yes | 4/4 fn |  |
| TextureProvider | yes | 1/1 | yes | 1/1 fn |  |
| ThreadUtils | yes | 4/4 | yes | 2/3 fn |  |
| Tile | yes | 2/2 | yes | 1/1 fn |  |
| Timer | yes | 3/3 | yes | 2/2 fn |  |
| TitleScreen | yes | 8/8 | yes | 2/7 fn |  |
| TracingException | yes | 8/8 | yes | 5/6 fn |  |
| TriangleNormal | yes | 2/2 | yes | 1/1 fn |  |
| UnderwaterMaterialRenderer | yes | 11/11 | yes | 10/10 fn |  |
| UnlitMaterialRenderer | yes | 6/6 | yes | 5/5 fn |  |
| VarbitType | yes | 4/4 | yes | 2/2 fn |  |
| VarbitTypeList | yes | 10/10 | yes | 6/9 fn |  |
| VarcDomain | yes | 3/3 | yes | 1/2 fn |  |
| VarpDomain | yes | 11/11 | yes | 7/10 fn |  |
| VarpType | yes | 4/4 | yes | 2/2 fn |  |
| VarpTypeList | yes | 8/8 | yes | 4/7 fn |  |
| VertexNormal | yes | 3/3 | yes | 1/1 fn |  |
| VorbisCodebook | yes | 6/6 | yes | sound530 |  |
| VorbisFloor | yes | 10/10 | yes | sound530 |  |
| VorbisMapping | yes | 2/2 | yes | sound530 |  |
| VorbisResidue | yes | 3/3 | yes | sound530 |  |
| VorbisSound | yes | 12/12 | yes | sound530 |  |
| Wall | yes | 2/2 | yes | 1/1 fn |  |
| WallDecor | yes | 2/2 | yes | 1/1 fn |  |
| WaterMaterialRenderer | yes | 11/11 | yes | 10/10 fn |  |
| WaterfallMaterialRenderer | yes | 7/7 | yes | 2/6 fn |  |
| WordPack | yes | 5/5 | yes | 2/4 fn |  |
| World | yes | 3/3 | yes | 2/2 fn |  |
| WorldInfo | yes | 2/2 | yes | 1/1 fn |  |
| WorldList | yes | 15/15 | yes | 6/14 fn |  |
| WorldMap | yes | 38/38 | yes | 26/37 fn |  |
| WorldMapFont | yes | 12/12 | yes | test_mapfont |  |
| client | yes | 29/29 | yes | 8/28 fn |  |

## Verification notes

- Phase 1 classes: `tests/unit/test_phase1.cpp` (golden `tests/golden/phase1.txt`) and the whole-cache test `test_cache`.
- Config types (Phase 2, first slice): the 20 `*Type` classes, their `*TypeList`s, `IntUtils` and `ColorUtils` are
  translated by `tools/java2cpp` (`translate.txt`). `test_config` decodes every id of every config type of the 530
  cache (92,835 lines) and matches `ConfigOracle` exactly. That covers decoding, `postDecode`, certificate/lent item
  generation and the list caches; the model/sprite builders in these classes compile but are not exercised yet, so
  the Tested column stays empty until their oracles exist.
- Assets (Phase 2, second slice): models (`RawModel`), animation (`AnimFrameset`/`AnimFrame`/`AnimBase`), sprite
  decoding (`SpriteLoader`, software and indexed sprites), procedural textures (`Texture`, every `TextureOp*`, the
  noise generators, `Js5GlTextureProvider`/`GlTexture` pixel path), fonts and `SoftwareRaster` text drawing are
  translated. `test_assets` matches `AssetOracle` on all 45,472 models, 2,724 framesets, 1,709 sprite groups (both
  decoders), 680 textures at both detail levels and 48 font renderings (53,029 lines). `SoftwareModel` and
  `Rasteriser` 3D rendering is covered by `test_scene` (SD scene oracle).
- Function coverage: configure with `-DRT4_FUNC_COVERAGE=ON`, for example
  `cmake -S . -B build-cov -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/zig-toolchain.cmake -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS=-g -DRT4_FUNC_COVERAGE=ON`.
  This compiles the game library with `-finstrument-functions`, and `src/jvm/FuncCoverage.cpp`
  records the functions entered. When `RT4_FUNC_COVERAGE=<file>` is set, each test appends the
  `rt4::` functions it ran and the ones it links. Tests that leave through `std::_Exit` call
  `jvm::runBeforeQuickExit` first. zig ships no clang profiling runtime, so this replaces
  `-fprofile-instr-generate`. `SDL_VIDEODRIVER=none build-cov/rt4` lists every function of the
  client and exits. `python tools/func-coverage.py <client list> <test files...>` prints ran/total
  per class: `--update PORTING_STATUS.md` fills empty Tested cells, and `--missing <Class>` lists
  what never ran. Compiler-made names (static field destructors, lambdas, C++ destructors) are
  left out. Measured on 2026-12-08: 1834/2740 functions. 51 classes never run, among them
  11 texture ops (Binary, ColorMultiply, ColorReplace, Emboss, Kaleidoscope, Mandelbrot,
  NormalMap, ShapeBezier, ShapeEllipse, TiledSprite, WaveInterference). `test_assets` builds every
  texture of the 530 cache, and none of them uses those ops.

## Phase 3 state (where to pick up)

- All classes not hand-ported are translated by java2cpp (`translate.txt` holds `*`); JDK members the
  port implements are declared in `tools/java2cpp/jdk-api.txt` (types in `provided.txt`).
- Run against a local JS5 server: `python tools/js5server.py testdata/cache530` (it also serves a
  one-world list on port 43600), a `config.json` with
  `{"ip_management": "127.0.0.1", "server_port": 43593, "world": 1, "wl_port": 43600}` in the working
  directory, and `rt4 -DclientHomeOverride=<dir with cache/runescape/...>/` (use a copy of the cache:
  the client writes to it). The client loads every archive and the world list and reaches its main
  loop with no `NotPorted` on the path; nothing is drawn past the loading screen yet.
- `RT4_TRACE=<text>` prints a symbolised native stack trace when a matching exception is created.
- java2cpp now handles `new Object()` (lock objects), `java.nio.ByteBuffer`/`ByteOrder`
  (`jvm/jdk.h`), boxed `Integer` and `String`-as-`Object` (`jvm::JInteger`, `jvm::JStringBox`), and
  `T[]` passed as `Object[]` (`jvm::CovariantArray`, which writes changed elements back after the
  call). That un-stubbed `ScriptRunner.run`, `Protocol.readPacketInternal` and
  `Component.decodeEventHandler`.
- The title screen renders in SD (logo, flames, menu scroll, fonts); the title music runs on the audio thread without exceptions.
  `-Drt4.screenshot=<png> -Drt4.screenshotAfter=<ms> -Drt4.exitAfter=<ms>` capture it headlessly.
- Fixed: the refcount methods of `JObject`/`JSharedObject` were named `retain`/`release`, so
  `MidiNote.release()` and `MidiDecoder.release()` (Java methods) hid them, and every `Ref<MidiNote>`
  that went out of scope nulled the note's fields instead of dropping a reference. That was the
  login-music `NullPointerException` and the `MidiDecoder` index -1 that followed. They are now
  `jvmRetainRef`/`jvmReleaseRef`/`jvmUnretainRef`/`jvmRefCount`.
- JOGL binding (PORTING_PLAN.md 4.7): `src/platform/jgl.{h,cpp}` define `jext::com_jogamp_opengl_GL2`
  with the 105 GL2 methods the client calls, keeping JOGL's Java signatures (array+offset -> pointer,
  `java.nio` buffer -> address of its position, `long` -> pointer-sized offset); entry points come
  from `SDL_GL_GetProcAddress`. Generated by `tools/jogl/gen_jogl.py` from `tools/jogl/gl2-methods.txt`
  (bytecode descriptors) and `gl2-constants.txt` (values read from the JOGL jar), which also writes
  the JOGL block of `jdk-api.txt`; `tools/jogl/extract.sh` rebuilds the inputs. `java.nio.Buffer`,
  `IntBuffer` and `FloatBuffer` exist in `jvm/jdk.h`. This translated ~130 HD bodies and the main
  scene draw (`SceneGraph.setShapedTile`, misnamed by the deob), which SD needs as well.
  Java finalizers of the Gl* resource classes run from their destructors.
- HD runs. `GlRenderer.init/swapBuffers/quit/checkContext/createAndDestroyContext` are hand-ported
  (GlRenderer is now Hand-ported) over `src/platform/jogl.h`: `GLDrawable`/`GLContext` on an SDL GL
  context. Every SDL window is created with `SDL_WINDOW_OPENGL` (RGBA8, depth 24, double buffered)
  because Windows fixes the pixel format at creation; the SD presenter is an SDL_Renderer on the
  `opengl` driver, shut down while a drawable is realized and recreated after. The context is created
  on the platform thread, released there and made current on the game thread. SDL has no child
  windows, so the drawable is the whole window and the generated GL2 moves the window coordinates of
  `glViewport`/`glScissor`/`glReadPixels`/`glCopyPixels` by the canvas's origin (`GL2::origin`).
  Verified on the login screen: start in fixed HD (mode 1) and resizable HD (mode 2), switch SD -> HD
  and HD -> SD from the SD/HD buttons (including the "keep this setting?" auto-revert).
- To start in HD, write the preferences file with `favoriteWorlds` (the startup window mode, misnamed
  by the deob) = 1 or 2 and `safeMode` = 0; the client sets `safeMode` on every start, so rewrite it
  before each run. The file is `<clientHomeOverride>/jagex_runescape_preferences.dat` (Preferences.encode,
  version 11: byte 28 is favoriteWorlds, byte 29 safeMode).
- Test hooks: `-Drt4.screenshot` reads the GL back buffer at the next swap when GL owns the window;
  `-Drt4.click=x,y@ms[;x,y@ms...]` injects left clicks at window coordinates.
- java2cpp now emits `Class::finalize()` in the destructor of every class that declares `finalize()`
  (the Gl* resource classes, BufferedSocket, Loc, Npc, Player); it was hand-inserted before and a
  `--refresh` would have dropped it.
- Anti-aliasing: multisampling is part of the pixel format, which is fixed when the SDL window is
  created, so a GLDrawable asking for a different sample count recreates the window (title, place,
  size and flags kept; Java replaces the canvas the same way). The client asks for 8 or 16 samples
  (`antiAliasingMode * 2 * 4`); a window can be created with a count the driver has no format for and
  come out not multisampled at all, so context creation checks and steps down (16 -> 8 here).
  `createAndDestroyContext` keeps the window's format (`GLDrawable::create(canvas, -1)`).
- Fixed: the platform's mouse tracker held raw pointers to the component under the pointer and the
  one pressed on; when the client replaced its canvas, the next click went to freed memory. They are
  `Ref`s now.
- Debugging: `RT4_TRACE=terminate` / `RT4_TRACE=crash` print the native stack for an uncaught C++
  exception or a crash (Windows).
- **Open (HD):** HD in game needs a game server (the scene itself is covered by scene530-hd).
- In fixed HD (mode 1) the login screen's HD button shows no tick: that is the cache's script 71,
  which ticks it only when `getDisplayMode` (op 5306) is >= 2, so Java does the same.
- SD scene oracle: `test_scene` (scene530, golden from `tools/java-oracle/scene-golden.sh`) matches
  `SceneOracle` on 123 lines. Three passes (Lumbridge, Lumbridge with low-detail preferences, Port
  Sarim) each load 2x2 regions as `LoginManager.rebuildMap` does for SD (`readStaticTerrain`,
  `readStaticLocs`, `buildScene`), hash heights, render flags, overlays, underlays and collision, then
  spawn 9 NPCs (people, chicken, cow, red dragon, King Black Dragon; sizes 1-5) as
  `decodeNpcFiles` does, posed on an idle-animation frame, and 5 players whose appearance blocks
  (default identikits of both genders, worn equipment, an NPC transform, an attack animation) go
  through `Player.decodeAppearance`, plus 4 projectiles (straight and arced, aimed at tiles, an NPC
  and a player), 2 tile spot anims and 2 entity spot anims created as the protocol does, then draw
  12 camera views three client cycles apart (entities added and projectiles/spot anims advanced
  each frame as `renderGameScene` does) with `SceneGraph.setPlainTile` at 512x334. The low pass also
  turns character shadows off. Every pixel matches (also in the
  checked Debug build). Determinism: Java initialises every rt4 class first, and both clients reseed
  `Math.random` (530) before `Rasteriser.setBrightness`, which adds a random jitter, and again before
  the scene build. Regions whose loc file is XTEA-encrypted (51_51, 47_49, 47_50) load as empty in both
  (the "T3" report is expected). With an image directory argument both write `<pass>-view<N>.ppm`.
- HD scene oracle: `test_scene --hd` (scene530-hd) draws the same three passes with `GlRenderer` and
  matches `SceneOracle --hd` on all 135 lines, every pixel. Java renders into a JOGL offscreen (FBO)
  drawable, C++ into an FBO on a hidden SDL window; both then run `GlRenderer.init`'s setup
  (`checkContext`, `initDefaultTexture`, `initGlState`), the HD parts of `DisplayMode.setWindowMode`
  and `client` loading (depth-sort mode, `ShadowManager`, `ParticleSystem`, sprites and fonts,
  light grid, noise textures), `rebuildMap`'s HD steps (atmosphere, light grid, underwater maps,
  shadow meshes) and `renderGameScene`'s GL branch (viewport, perspective, fog, lights, material
  camera), then read the frame back. The low pass also turns HD lighting and water detail off. The
  golden only holds for the GL driver that wrote it: rerun `scene-golden.sh` after a driver change.
- Both scene modes now also call `clearSceneScenery` and `resetAnimatedTextures` after each frame
  and clear the config caches between passes (as `rebuildMap`'s `client.unload` does); the test exits
  through `std::_Exit` like the client, since static destructors would run GL finalizers after
  `GlCleaner`'s lists are gone.
- 2D drawing oracle: `test_ui` (ui530 and ui530-hd, goldens from `tools/java-oracle/ui-golden.sh`)
  matches `UiOracle` on 258 frames in each mode: raster primitives (filled and outlined rects with and
  without alpha, lines of every slope, thick lines, clipping), every `Sprite` operation (plain, alpha,
  resized, flipped, rotated/zoomed, edge clipping) on 13 sprites from `Sprites.load`, indexed sprites
  (scrollbars, name icons) and the three fonts with tags (colour, underline, strike, shadow, images)
  in every alignment and effect (wave, wave2, shake, interface text boxes, paragraphs, clipped). SD
  draws with `SoftwareRaster`/`SoftwareSprite`/`SoftwareFont`, HD with `GlRaster`/`GlSprite`/
  `GlFont` into an offscreen framebuffer as in the scene oracle.
- Particles: nothing to port. The Java client stubs them: `RawModel` skips the emitter and effector
  data when decoding, and `ParticleSystem.update()` is empty (`load()` only sets GL point
  parameters).
- Interface oracle: `test_interfaces` (interfaces530 and interfaces530-hd, goldens from
  `tools/java-oracle/interfaces-golden.sh`) matches `InterfaceOracle` on 40 lines in each mode. The
  login screen and interfaces 149, 320, 387, 192, 271, 261, 464, 182 and 137 are each set up as the
  top-level interface the way `resetToLoginScreen` does (layout, on-load CS2 scripts), then drawn
  with `renderTopLevelInterface` on the first frame and after 25 and 50 cycles of
  `updateAnimations`. The setup mirrors `mainLoad` (every config list, `InterfaceList.init`,
  sprites, fonts, textures) and fills `client.js5ArchiveN`. The login screen's script 1172 throws
  inside `getDisplayModes` (no `SignLink`); both clients report it and carry on identically. The
  game frames (548, 746) are left out because their viewport component draws the game scene.
- In-game screen oracle: `SceneOracle --game` and `test_scene --game` (game530 and game530-hd,
  goldens from `tools/java-oracle/scene-golden.sh`) build each scene pass as before, then draw it as
  the client's game loop does: the minimap rendered as `SceneGraph.checkPlaneChange` renders it, the
  roofs mode, and the fixed (548) and resizable (746) game frames as the top-level interface. Their
  viewport component runs `ScriptRunner.renderGameScene` with the camera following the local player
  (`Camera.cameraType` 1, five yaw and pitch targets), and the minimap and compass components are
  drawn too. All 105 SD lines and 117 HD lines match. A software `FrameBuffer` stands in for the
  AWT one so that `MiniMap.renderMap` can hand the raster back. `Sprites.load` tints the map
  sprites by a `Math.random()` amount, so this mode seeds it before loading sprites.
  - Fixed: `GlAlphaSprite` textures were uploaded without their alpha channel. Java's `GlSprite`
    constructor calls `uploadPixels` virtually and so reaches `GlAlphaSprite`'s override, but a C++
    base constructor runs `GlSprite::uploadPixels`. This made the resizable frame's side panel
    opaque in HD. `GlSprite` now has `Deferred` constructors that only set the fields, and
    `GlAlphaSprite` calls `upload()` from its own constructor. A scan of the Java source for other
    constructors that call a method a subclass overrides found no other case.
- The game screen oracle now fills the frames as a logged-in client has them. The 22 sub-interfaces
  the server opens with IF_OPENSUB go in through `Protocol.openTopLevelInterface`: the chatbox (752,
  with the chat 137 in 752:9), the chat settings bar (751), private messages (754), the four orbs and
  the 15 tabs. The slots came from the frames' layer geometry, because no server source is at hand.
  The inventory is filled as UPDATE_INV_FULL fills it (item icons rendered from models), and chat
  lines are added with `Chat.add`. Each view runs `client.mainUpdate`'s component triggers
  (`processSubInterface`, then the high, medium and low hook queues), which is how the chat's
  on-message script writes the lines. Players and NPCs carry overhead chat (every colour and
  effect), hitmarks and health bars. SD and HD match Java in both builds.
  - Fixed: in the Debug build, game530-hd used to fail on most runs on lumbridge-low view 3, with
    some faces of the black dragon in the flat fog colour (0xC8C0A8). Every animated model is drawn
    through one stream VBO (here 871) that `GlVertexBufferObject.updateArrayBuffer` rewrites with
    `glBufferSubData` for each model. A `glFinish` before those rewrites, or after the dragon's
    draw alone, made the failure go away. So a rewrite was reaching the dragon's draw while that
    draw was still in flight. The GL spec forbids that, and the driver did it anyway, depending on
    timing. No draw in the scene uses client-side arrays. `updateArrayBuffer` now orphans the store
    (`glBufferData` with the same size and no data) before the sub-data call. The buffer then holds
    exactly what Java's holds. `GlVertexBufferObject` is Hand-ported for that one call. Java
    issues the same calls, so the Java client could hit the same driver race.
- Mini menu oracle (game530, game530-hd): after the five game views, `runGame` puts the mouse on 11
  probe points in both frames and does what `LoginManager.processInterface` and the in-game draw
  do: reset the menu to Cancel, draw the frame (the scene's picking and `addEntries`, and
  `addComponentEntries` for the tabs and the inventory, fill it), `sort`, and draw the hover tooltip.
  Then a click at the same point opens the menu through `ScriptRunner.layoutMiniMenu`, the mouse
  moves onto the top entry, and the frame is drawn again with `drawA` (plain) or `drawB` (styled).
  Every entry is checked (op text, action, cursor, key, arguments), as are the menu geometry and both
  images. The probes hit players (the server's options set as SET_PLAYER_OPTION sets them: Attack,
  Follow, Trade with, and Req Assist as a lower-priority option), NPCs with combat-level colours
  (King Black Dragon's Attack deprioritised), a door's loc ops, inventory items, a tab button, and a
  menu clamped to the screen edge. `walkText` is set as the client's login reset sets it. No script in
  the 530 cache calls op 5424, so the test sets the styled menu's colours and sprites (23, 34, 802,
  1012, 414) as that op would. SD and HD match Java on all 334 lines, in Release and Debug.
- Menu actions: after each probe's open menu, every entry is chosen in turn (`MiniMenu.doAction`, top
  entry first), and the bytes it writes to `Protocol.outboundBuffer` are checked, with the click
  cross and the item-use and targeting state. That covers walking (`PathFinder` and the walk
  packet), NPC, player, loc and object ops, examine, Use (item-use mode), and a tab button's
  IF_BUTTON. State carries over from one action to the next in both clients; item-use and targeting
  are reset after each probe. The outbound cipher is keyed with a fixed seed. This fork turns ISAAC
  off (`GlobalConfig.USE_ISAAC`), so the opcodes go out in plain text. 248 actions match in SD
  (464 lines) and HD (452 lines).
- Protocol oracle (game530, game530-hd, Lumbridge pass, after the menu probes):
  `tools/java-oracle/protocol-stream.py` writes `tests/data/protocol530.txt`, 10 cycles of server
  packets (61 packets). Both oracles frame each packet with its opcode and size (from
  `Protocol.PACKET_LENGTHS`; a fixed-size mismatch is reported). They feed the bytes to a
  `BufferedSocket` over an in-memory socket: Java subclasses `Socket`, and C++ uses the new
  `java_net_Socket::fromStreams`. Each cycle runs `Protocol.loop` and draws the frame. It checks
  the bytes read and left over, what the client sent (the preferences packet and the IF verify
  packets; `BufferedSocket`'s writer thread is a dummy request that never runs, so the oracle
  takes the bytes from its ring), the mixed sound effects (the mixer and resampler set up as
  `client.mainLoad` does), the pixels, and a state digest: varps, varcs, stats, run energy,
  weight, reboot timer, chat, inventories 93 and 94, the top-level interface, walk text, player
  options, minimap state, hint arrow, interface 241's components, camera, friends, ignores,
  clan, GE offers, projectiles, spot anims, loc changes, object stacks, NPC and player
  animations, and the local player's tile. The packets covered are varps, varbits, varcs, game
  messages (with a trade request), stats, run energy and weight, chat filters, IF_SETTEXT1/2/3,
  an NPC chat dialogue opened in the chatbox with heads, animations, colour, hide, position,
  angle and rotation, partial and full inventory updates, interface settings, SET_INTERACTION,
  walk text, DELETE_INVENTORY, an enclosed zone update (object add/count, loc add/delete,
  projectile, spot anim), NPC animation, entity spot anims, hint arrow, camera shake, angle and
  reset, minimap state, reboot timer, GE offers, friends, ignores, clan join and update,
  RESET_ANIMS, FORCE_VARP_REFRESH, IF_CLOSESUB, zone-follows plus OBJ_DEL, a local teleport, and
  IF_OPENSUB to the resizable frame. `DelayedStateChange` holds a CLIENT_SETVARC back for
  500 ms of `MonotonicClock` time, so the oracles add a second to `MonotonicClock.leapMillis`
  before each cycle. Without that, how many cycles the delay spans depends on each client's
  speed. (`ReflectionCheck` is covered by the SignLink cycles below.)
- Protocol oracle slice 2 (cycles 10-13): PLAYER_INFO and NPC_INFO, bit-packed by the
  generator's `Bits` writer. They cover the local player walking, updating only extended info,
  and teleporting (type 3, 7-bit coordinates). Listed players and NPCs stay put, walk, run, get
  only extended info, or are removed. Players and an NPC are added relative to the local
  player, with the terminator id written only when the reader would otherwise read on. Player
  masks covered: animation, forced chat ("~" goes to the chatbox), two hits with the health
  bar, appearance (identikit and an NPC form), face entity, face tile, slot animations, spot
  anim and forced movement. NPC masks covered: hit, animation, face entity, spot anim (0x80;
  Java's plugin hook does nothing in the oracle), chat, type change, slot animations and face
  tile. A last empty cycle lets the movement play out. Each cycle adds a line per player and
  per NPC: tile, fine position, queue size, angles, animations, facing, last hit, health bar,
  chat, forced move and slot animations. Public chat (0x80, Huffman) is not covered yet. SD
  (576 lines) and HD (580 lines) match Java in Release and Debug.
- Protocol oracle slice 3 (cycles 14-16): REBUILD_NORMAL moves the map two zones west (to zone
  404,406, a 3x2 block of regions without XTEA keys), and the local player keeps its world
  tile. `LoginManager.loadRegion` shifts every player, NPC, object stack and loc change, and
  sets game state 25. As `client.mainLoop` does, the oracles call `LoginManager.rebuildMap()`
  while the state is 25 and `Protocol.loop()` once it is 30. That runs the real
  `rebuildMap`, SD and HD (underwater maps, shadows, light grid, fog): fetching the region files,
  `client.unload`, terrain and locs, `buildScene`, ground objects, the pings, and the
  map-loaded packet (110). The oracles now give the client a `GameShell.canvas` that is never
  shown (`Fonts.drawTextOnScreen` draws the loading message through it) and a
  `GameShell.timer` (`rebuildMap` resets it). The frame after the rebuild shows the same part
  of Lumbridge, drawn from the new origin. SD (606 lines) and HD (610 lines) match Java in
  Release and Debug.
- Protocol oracle slice 4 (cycles 17-18): public chat (player mask 0x80). The generator reads
  the Huffman table (archive 10, group "huffman") from the disk cache through
  `tools/js5server.py`'s reader, assigns codewords as `HuffmanCodec`'s constructor does, and
  writes each message as `WordPack.encode` would, with the bytes reversed: the client copies
  them with `Buffer.igdata`, last byte first. The oracles set up `WordPack` as `client.mainLoad`
  does. Covered: the local player, a coloured message with an effect, an admin's message
  (crown icon), and a player renamed (appearance) to someone on the ignore list, whose next
  message is dropped. The decoded text goes through `encodeMessage` (sentence case) and
  `Font.escape` into the chatbox and the overhead text. Cycle 19 sends private and clan
  messages, Huffman coded straight after the header (not reversed). It covers a private
  message, the same message id again (dropped: seen in the last 100), one from an ignored
  name (dropped), an admin's message from that name (kept, since rights above 1 skip the
  ignore list), an echo of a message sent, and a moderator's clan-channel message. The chat
  digest now shows the last six entries with their clan. Cycle 20 is quick chat, with the
  oracles initialising `QuickChatPhraseTypeList` (archives 24 and 25) as `client.mainLoad`
  does. It covers public quick chat (mask 0x80 with bit 0x8000) of a plain phrase and one with
  a level value, a private quick chat with an enum value ("Ape Atoll"), an admin's, and an echo.
  A malformed PLAYER_INFO (a length that does not match) makes Java's oracle hang in the
  client's error path, so a wrong packet shows up as a timeout, not a diff. SD (646 lines) and
  HD (650 lines) match Java in Release and Debug.
- Protocol oracle slice 5 (cycles 21-23): REBUILD_REGION, a dynamic map. It covers 13x13
  chunks per level, bit-packed as level, chunk x, chunk y and rotation, with one XTEA key
  block per source region. Level 0 copies the static map's chunks, with a 3x3 block rotated
  every way and an empty top row; level 1 takes the castle's upper floor in two columns. The
  zone moves 8 tiles, so the entities stay inside the 104x104 area. `rebuildMap` then runs
  `readDynamicTerrain` and `readDynamicLocs` (rotation, clearing empty chunks) in SD and HD. SD
  (676 lines) and HD (680 lines) match Java in Release and Debug.
- Protocol oracle slice 6 (cycles 24-30): sounds and music. SYNTH_SOUND and an area sound (zone
  packet SOUND_AREA next to the local player) go through `SoundPlayer` into the sound mixer.
  MIDI_SONG (archive 6) and MIDI_JINGLE (archive 11) go through `MusicPlayer` and `MidiPlayer`
  into a `MidiPcmStream`, which the oracles set up as `client.mainLoad` does. Each cycle runs
  `MidiPlayer.loop()` before the packets, as `client.mainLoop` does, and then
  `MidiPlayer.tryStartLoadedSong()`, which `client.mainRedraw` calls. Each call resolves a few
  more instruments: the song needs 39 calls, and the client redraws many times a tick. So the
  oracles call it until the song starts, at most 100 times, as `test_sound` does. The cycle
  line adds a hash of 441 samples (20 ms) of the music stream. SD (746 lines) and HD (750
  lines) match Java in Release and Debug.
- Protocol oracle slice 7 (cycles 31-32): LOGOUT. `LoginManager.processLogout` closes the
  socket and clears the scene, every player and NPC, the caches and the varps, then calls
  `resetToLoginScreen`. That sets game state 10 and plays the title song. The oracles now
  mark the placeholder writer request as failed from the start, so `BufferedSocket.close` does
  not wait for it. They keep their own reference to the socket, since LOGOUT drops
  `Protocol.socket`, and give the client a `Js5NetQueue` with no connection, plus
  `MusicPlayer.titleSong`, as `client.mainLoad` sets them. The digest prints "-" for empty NPC
  and player slots. The scene passes after the protocol phase (lumbridge-low, port-sarim) set
  up their own world, but they keep what the protocol phase left: chat, inventories, the
  reboot timer, and the state after logout. Their frames show it, and both clients agree. SD
  (766 lines) and HD (770 lines) match Java in Release and Debug.
- Protocol oracle slice 8 (cycles 33-40): logging back in. First come three refused logins:
  invalid credentials (3), a world hop (21, with the wait the client keeps in `hopTime`) and a
  disallowed login (29, with `disallowResult`). Each stays on the login screen and closes its
  socket. The client logs in again through
  `LoginManager.loop`. The oracles run `startLogin`. At first they also did steps 1-2, which
  open the socket through the SignLink; the client now does those too (see the SignLink login
  note below). The later steps:
  - step 3 reads the server key and sends the login block, whose RSA block uses
    `BigInteger.modPow`;
  - steps 4 and 8 read reply 2 and the 14-byte account block (staff level, player index,
    members);
  - step 9 reads the first packet, REBUILD_NORMAL. ISAAC is off in this build, so its opcode
    is plain.

  The client's keys come from `Math.random`, which the oracles seed, so the sent bytes are
  compared whole. They set the applet's `settings` parameter and `advertSuppressed`, so step 8
  does not call the browser. On the login screen each cycle calls `LoginManager.loop`, as
  `client.mainLoop` does. The interfaces are drawn only once one is open, as in
  `client.mainRedraw`. The map is built, the server opens frame 548, and PLAYER_INFO teleports
  the player in with an appearance. A "login" digest line (game state, step, reply, account
  fields) follows each cycle line. SD (879 lines) and HD (891 lines) match Java in Release and
  Debug.
- Protocol oracle: an inventory drag (cycles 9-16, before the switch to the resizable frame).
  A new stream directive, `mouse x y pressed click`, sets the mouse for a cycle. The frame's
  menu is built at that point, and a click goes through `Protocol.loop`, which sends the click
  event (opcode 75) and calls `processDefaultAction`. Here the mouse hovers over slot 0, presses
  (the object is picked up), moves to slot 5 and holds for five cycles, then releases.
  `Protocol.loop` swaps the objects in the component and sends the move (opcode 231). A "drag"
  digest line follows each cycle: the dragged component, the slot under the mouse, the cycle
  count, and slots 0 and 5 of inventory component 149:0. The deob swapped two names:
  `MiniMenu.clickedInventoryIndex` is the slot under the mouse, and
  `InterfaceList.mouseOverInventoryObjectIndex` is the slot picked up. SD (1111 lines) and HD (1095 lines)
  match Java in Release and Debug.
- Protocol oracle: keys. The `mouse` directive also holds ctrl and shift (a fifth field, bits 1
  and 2) until the next `mouse` line.
  - Cycles 17-19: a shift-click on the scene. `MiniMenu.processClick` takes the second entry,
    as `Cheat.shiftClick` (on by default) does.
  - Cycles 52-55: after the re-login as staff level 2, a ctrl+shift click on the minimap. The
    minimap acts on the click a cycle later, so the keys stay down one more cycle. `Cheat.teleport`
    then sends the `::tele` command through `Cheat.execute`.

  `Cheat.execute`'s first call, `PluginRepository.ProcessCommand`, is not in the port. With no
  plugins loaded it does nothing in Java either. SD (1195 lines) and HD (1207 lines) match Java in Release
  and Debug.
- World map oracle: after the protocol cycles, the Lumbridge pass opens the world map (755).
  It runs `MapList.init` as `client.mainLoad` does, then script op 5205's
  `WorldMap.switchMap("main")`. The map then loads a step a frame as `WorldMap.render` draws its
  loading bar: underlay, overlays, locs and labels. The font steps (70 to 100) are skipped by setting
  the load to 100: Java draws `WorldMapFont` glyphs with AWT and the port with a TrueType face, so
  they do not match exactly, and with no font `renderMapLabels` draws no label text. The finished map (tiles
  and icons) is then dragged by a click and two moves, zoomed to 100% and panned to Lumbridge castle
  with a pulsing icon highlight. A "worldmap" line per frame holds the load, zoom (in thousandths,
  since the port's float printing differs from `Float.toString`), view, pan, viewport, drag state,
  pulse and the pixel hash.
  - WorldMap's static initializer tints the map by two `Math.random` amounts, drawn before any
    seed. Both oracles draw them again from the seeded random and store them; Java needs
    `sun.misc.Unsafe` for that, because the fields are final.
  - Ctrl and Shift, still held from the protocol's minimap teleport, are let go first: a ctrl-click
    on the map is a staff teleport.
  - The overview (1401) is hidden on this screen, so it is not drawn.

  SD (1290 lines) and HD (1302 lines) match Java in Release and Debug.
- Protocol oracle: typing (cycles 20-25). A `type` directive queues characters as
  `Keyboard.keyTyped` does, and Enter as `Keyboard.keyPressed` does. Each cycle now runs
  `Keyboard.loop()` first, as `client.mainLoop` does. `Protocol.loop` hands the keys to the chat
  input's key hook (137:51, script 73). On Enter that script sends `::` lines to `Cheat.execute`
  (op 5008), which sends each command to the server (opcode 44). The cycles type `::tween` and
  `::shiftclick` twice each (they are toggles), then `::qa_op_test` and `::noclip`. The oracles
  clear `qaOpTest` when the protocol phase ends, because no command turns it off. The "drag" line
  adds the tweening, shift-click and qa flags, and one collision flag.
  - Two fixes in the oracles' setup made typing possible. The protocol phase now starts with
    every varc at -1, as the login's session reset leaves them; script 73 takes typing only while
    varc 130 is -1.
  - The chat (137) was opened into 752:9, a 479x96 dialogue layer, so its input line at y=113
    was clipped away and never processed. It now goes into 752:8, the 507x130 layer that fits it.
    Every frame with the chatbox changed: it has a scrollbar and the "Name: *" input line, and
    an examined count shows as a chat line rather than a "Click here to continue" box.

  SD (1267 lines) and HD (1279 lines) match Java in Release and Debug.
- Menu clicks: after each mini menu probe's `doAction` lines comes a left click at the probe
  point through `Protocol.processDefaultAction`, with the menu closed. The top entry goes through
  `MiniMenu.processClick`, and an inventory object is picked up for a drag
  (`clickedInventoryComponent`). The "click" line prints the sent bytes and the click, drag and
  target state. After the fixed frame's probes, three more cover spells: the Magic tab (its
  click shows the spellbook), Wind Strike (action 32, `MiniMenu.startTargeting`, kept selected
  through a new "keep" probe column), then the first scene point again. That point now offers
  "Cast Wind Strike ->" the woman and the player, which send the spell-on-NPC and
  spell-on-player packets. SD (974 lines) and HD (964 lines) match Java in Release and Debug.
- Protocol oracle: the SignLink (cycles 68-71). A `signlink` stream directive makes
  `GameShell.signLink` a stand-in from that cycle on. The stand-in has no thread and no files:
  Java's comes from `Unsafe.allocateInstance`, the port's from a new no-argument `SignLink()`.
  Before each cycle, the test answers the requests queued in the last one: reverse DNS with
  "oracle.example", a URL opened (or failed, for one ending in "fail"), and anything else
  refused (status 2). `SignLink.osName` is "windows", so URL_OPEN asks the SignLink to open the
  URL. The four packets are:
  - LAST_LOGIN_INFO (`Player.lastLogAddress`);
  - SET_SETTINGS_STRING (with no applet, only `client.settings` changes);
  - URL_OPEN, twice: once opened, once failed. A failure goes to `ScriptRunner.openUrl`, now
    ported. In the application it does nothing, since there is no applet context or page;
  - a reflection check with seven entries.

  `ReflectionCheck` is now ported. `classForName` throws ClassNotFoundException for every name
  except the primitives and the JDK's packages. The deob does the same for the obfuscated names a
  server asks for ("client"): code -1. The JDK's classes are found, and the SignLink then refuses
  to reflect on them: -5 for a field, -6 for a method. An entry of an unknown type fails when
  answered (-19). The answer (packet 163) is compared byte for byte. Names in `rt4.*` are the one
  case where Java answers for real and the port cannot. The port's failed openUrl request now
  carries a non-null result, as Java's does (it held the error text aside before). Request 15
  reads `intArg2`, as Java does (nothing sends it). A "signlink" digest line follows each cycle
  from the directive on. SD (1342 lines) and HD (1354 lines) match Java in Release and Debug.
- Protocol oracle: the login through the SignLink (cycles 49-61). The stand-in SignLink now goes
  in at the login screen, and the client runs every login step itself. Step 1 asks the SignLink
  for a socket. The stand-in answers in the next cycle with a socket on the server stream, so
  each login takes one more cycle. Each oracle runs a helper thread, the stand-in's "own" thread.
  It refuses each writer-thread request (2) as soon as it is queued, because `BufferedSocket.close`
  waits for that answer. A refused login closes its socket in the same cycle it wrote. The
  writer request holds its `BufferedSocket`, so the oracles print the bytes of every socket the
  client made. After the three refused logins comes reply 23 (try again): the client closes the
  socket, goes back to step 1 once, and the second handshake gets through. The oracles no
  longer do steps 1-2 themselves. SD (1437 lines) and HD (1445 lines) matched Java in Release
  and Debug. In HD, though, the logins never ran: see the reconnect note.
- Protocol oracle: a lost connection and the reconnect (cycles 72-75). A new `drop` stream
  directive makes the server stream's next `available()` throw an IOException, once.
  `Protocol.readPacket` catches it, and `handleConnectionLost` keeps the socket aside and sets
  game state 40. The oracles now run `client.mainLoop`'s state-40 branch: `LoginManager.loop`
  logs in again over a new socket, with login type 18 (a reconnection), and reply 15 calls
  `LoginManager.reconnect`. That goes back to game state 30 with the scene kept and closes the
  old socket. A game message then arrives over the new socket.
  - The oracles also missed a branch of `client.mainLoop`: it builds the map in game state 28
    as well as 25. In HD a logout goes to 28, which loads the login screen's own map. The
    oracles stayed in 28, so the HD logins of the slices above never ran; both clients agreed
    on that, so it went unnoticed. HD now builds that map and logs in, retries and reconnects
    as SD does.

  SD (1489 lines) and HD (1493 lines) match Java in Release and Debug.
- Protocol oracle: the world list and a world hop (cycles 76-84), after a second logout. A new
  `worldlist` directive calls `WorldList.fetch` in that cycle, as the world switcher's script op
  does. It opens a socket through the SignLink, sends 255 and its checksum, and reads a list of two
  worlds; a "worldlist" digest line shows the sorted worlds. On the login screen the oracles now
  call `LoginManager.loopAuto` before `loop`, as `client.mainLoop` does. `login ... hop` logs in
  with no world chosen (`Player.worldId` -1). The fork's hop is broken in Java too, and the port
  keeps it: `startLogin` RSA-encrypts the hop block into a 128-byte `Buffer`, and with the 1024-bit
  key that is 129 bytes, so it throws ArrayIndexOutOfBoundsException. `hopStep` is already 1, so
  `loopAuto` carries on and sends what is left in `Protocol.outboundBuffer` (the world list
  request). The server's answer (101, world 2) still goes to `WorldList.hopWorld`, now ported, and
  the login goes on to `world2.oracle`. The oracles' login directive now runs `startLogin` once
  even when it throws.
  - Also ported: `JagString.browserControlCall` and `ScriptRunner.isShowingVideoAd`. This fork's
    `BrowserControl` calls no JavaScript and returns null, so the first returns null and the
    second is always true (Java unboxes the null, throws, and catches it). Before, step 8 of every
    login threw NotPorted from `browserControlCall`, and a catch of Throwable hid it. A real login
    reaches that call whenever adverts are not suppressed.

  SD (1596 lines) and HD (1590 lines) match Java in Release and Debug.
- `CursorManager` and `FullScreenManager` are ported on SDL. Both constructors threw NotPorted
  before, so the SignLink had neither: full screen was offered as unsupported, and cursor
  requests failed. The platform layer gains:
  - `Component::setCursor`: a custom ARGB cursor through `SDL_CreateColorCursor`, or null for the
    default. SDL has one cursor for all its windows, and the client has one window.
  - `platform::mouseMoveGlobal`, for Robot's `mouseMove`.
  - The display functions behind GraphicsDevice: the first display's modes, its current mode,
    `setFullScreenWindow` and `setDisplayMode`. A mode's bit depth is bytes x 8, so 32 as AWT
    reports on Windows; SDL's own 24 for XRGB would mislead the client. After each change the
    frame takes the window's size, because `DisplayMode.setWindowMode` lays the canvas out by it
    right after.
  - `FullScreenManager.exit` leaves full screen and then checks the mode is the previous one: SDL
    restores the desktop mode itself.

  `test_platform` runs both managers on SDL's dummy video driver, a display in memory, so no real
  monitor changes mode. It covers the mode list, entering full screen (the frame takes the mode's
  size), exiting (the resolution check), the cursor requests, and the NullPointerException Java
  throws for no component. Its one mode means no mode switch is exercised.
  Verified on a real 2560x1440 monitor: Graphics Options on the login screen, "High detail
  (fullscreen)" at the desktop's own size, runs script op 5300, then SignLink requests 5 and 6, and the
  client gets its full-screen frame. It draws the HD login scene at 2560x1440 with the "keep this
  setting?" dialog. Answering No leaves full screen (request 7, the resolution check passes) and goes
  back to the SD window. That crashed at first: a component's parent was a raw pointer, and
  `GameShell.addCanvas` removes the canvas from the full-screen frame after the client has dropped
  it. A component now holds a counted reference to its parent while it is in it, as Java's does
  (checked in `test_platform`). Not yet tried: a size other than the desktop's, and the custom
  cursors in game (the "cursors" option).
  The test hooks (`-Drt4.click`, `-Drt4.screenshot`) use the full-screen window when there is one.
  A saved startup mode of 3 (`favoriteWorlds`, byte 28) is not a way into full screen: startup asks for
  -1x-1, no mode matches, and the fallback calls `setWindowMode` again with the same mode, as in Java.
- The login timeouts are in the protocol stream. A `stall N` directive runs the login screen's
  `loopAuto`/`loop` N more times in a cycle with nothing new, and prints `loops`, `errors`, the
  game port and the hop's `hopLoops`/`hopErrors`/world list port. The oracles' `login` sets the
  ports a live world has (43594, alternate 443); the stand-in ignores them.
  - Login: the server sends the handshake's first byte and never the key. After 2000 loops the
    client closes the socket and goes to port 443; after 2000 more the reply is -5. Step 2 reads
    that first byte blocking, with no loop count, so a server that sends nothing at all hangs
    the client there (in Java too).
  - Hop: the first 1500 loops wait for the SignLink's socket and the world list port goes to 443;
    on the second socket the server answers 101 and never the world, and after 1500 loops the
    reply is -5.
- A song resumes after a jingle. A `listen N` directive mixes N more 20 ms chunks of the sound
  effects and music before a cycle (time passing on the audio thread). It prints the music's hash,
  then the player before and after the cycle's `Protocol.loop`. Jingle 0 is 40-60 s long, so
  `jingle-end` listens for 60 s. The jingle has ended (`playing=false`), and `SoundPlayer.loop`
  plays song 1 again (`jingle=false`, state 1). The next three cycles' music hashes equal
  `song0`-`song2`'s: the song starts over from its beginning.
- World map fonts. `WorldMapFont.preRenderGlyph` was still a stub, so opening the world map in the
  client threw NotPorted at 70% (the scene oracle skips those steps). Its alphabet was also held as
  UTF-8 and indexed by byte, so every glyph after `"` and the whole `CHAR_INDEXES` table were wrong.
  - Java draws the glyphs hinted and without antialiasing. stb_truetype has no hinting, so on
    Windows `platform/Text.cpp` now takes one-bit glyphs and advances from GDI; elsewhere it still
    uses stb_truetype.
  - Helvetica is a composite font in Java on Windows, so its line metrics are the largest of
    Arial's, Wingdings' and Symbol's, rounded as `FontDesignMetrics` does, with the leading.
  - `test_mapfont` compares the eight fonts with `FontOracle.java` (`font-golden.sh`; the golden only
    holds for the machine that wrote it). The line metrics and `CHAR_INDEXES` match. 965 of the 1112
    glyphs are identical; the rest differ by at most 10 pixels, and 36 advances by one, because GDI
    and Java's FreeType round differently. An exact match would need FreeType.
  - `test_scene --game` also runs the font steps after the compared frames, and checks that the map
    draws its labels.
- The last stubs:
  - The window has its icon (`tools/icon.py` writes `gen/Icon.h` from the Java client's
    `saradomin.png`).
  - `ImageProducerFrameBuffer`, the fallback when `BufferedImageFrameBuffer` fails, draws its pixel
    array through `Graphics::drawPixels`. It has no test.
  - `JagString.fromParameters` throws NullPointerException, as an Applet without a page does.
  - Left out on purpose, with a note in the header: `JagString.toUrl` and `toRelativeUrl` (applet
    page links) and `client.saveScreenshot` (plugin API). Nothing in the port calls them.
- SMAA, which the Java client does not have (`platform/Smaa.cpp`, `third_party/smaa`), off by default so
  that HD still matches the goldens. `ScriptRunner.renderGameScene` calls
  `GlRenderer::antiAliasViewport` after the scene and before the overheads; the passes work on a copy of
  the viewport and put the GL state back. Set in the graphics options or by `::smaa <preset>` (not sent
  to the server), which save it as a 35th byte of the preferences file (Java's client ignores it);
  `"smaa"` in `config.json` counts until then, and `-Drt4.smaa=<preset>` goes over both. Models drawn in interfaces are not smoothed. It needs GLSL
  3.30 in the compatibility context, so macOS's legacy 2.1 context will not have it. `test_smaa` checks
  it; `test_scene --hd --game --smaa <image dir>` writes pictures to compare.
- The SMAA control in the graphics options (`SmaaMenu.cpp`). Interfaces 742 (in game) and 744 (login
  screen) come from the server's cache, so the client copies their Anti-aliasing control as they load
  and gives the copy its own versions of the scripts behind it: 1118/1359 fill it in, 1145/1213 take a
  choice, 1146 closes 742's other lists. The calls are added to 1845/1174 as those load. If a cache's
  interface or scripts differ from the ones expected, that screen is left alone. It is only on in the
  client itself; `test_interfaces` turns it on after the goldens and checks it.
- The port's own menu on F10 (`PortMenu.cpp`), after slim_platform's `menu.c`. The game's thread draws
  it as a bitmap and `platform/Overlay.cpp` lays that over the finished frame, in `presentWindow` (SD)
  or `GLDrawable.swapBuffers` (HD), and takes the input while it is open. The cache's interfaces bind
  F1 to F8 and its scripts Esc, so those stay the game's. Its settings are bytes 36 to 45 of the
  preferences file. Screenshots (`-Drt4.screenshot`, `shot`) are of the window as presented.
- Texture detail (`TextureDetail.cpp`), which the Java client does not have, off by default. Mipmapped HD
  textures (all but 6 of 680) get an FSR 1 image 2 or 4 times their size above Java's own images, which
  stay as they were as the lower mipmap levels. `platform/Fsr.cpp` makes them on
  `platform/TextureCache.cpp`'s threads, which keep them in files keyed by the checksums of archives 8
  and 9; `client.mainLoad` state 100 waits for that, and a texture drawn before its image is there is
  drawn as Java does until it is. Making the textures larger
  by running their operations at 256 or 512 was tried and dropped: they are designed for their size, and
  get double lines and shards. `test_fsr` checks all but the client's part.
- The SD picture enlarged to the window (`platform/Scaling.cpp`), which the Java client does not do, on by
  default. `presentWindow` repeats each pixel a whole number of times, then filters that to size; mouse
  events are given in the canvas's own pixels, so the game doesn't know. HD draws at the window's size.
- The HUD's scale, which the Java client does not have. `GameShell::fitCanvas` makes the canvas smaller than
  the window, and `GameShell::windowX` and the like turn its places into the window's for `glViewport` and
  `glScissor`, where Java has `canvasScale` for HiDPI. So the scene and model previews are drawn with every
  pixel of the window. `HudFilter.h` puts `platform/SharpTexture.cpp`'s shader around each 2D draw while the
  scale isn't 100%; at 100% the drawing is Java's.
- The server list (`ServerList.cpp`, F10), which the Java client does not have. `client.mainInit` calls
  `ServerList::apply`, which puts a chosen server into `GlobalJsonConfig::instance`, where the connections
  take it from; the world is the port less 43594. Restarting is `platform/Restart.cpp`, as the program exits.
- Game controllers, which the Java client does not have (`platform/Gamepad.cpp` over SDL's game controllers,
  `PadControls.cpp` for what they do; `GAMEPAD_PLAN.md`). `GameShell::mainInputLoop` calls `PadControls::frame`
  before each frame. The camera's position is sent as for the arrow keys, and any use counts against the idle
  logout. `-Drt4.control` has `pad <button> [ms]`,
  `hold <button>`, `release <button>` and `stick left|right <x> <y> <ms>`.
- The left stick sends ordinary ground clicks (`MOVE_GAMECLICK`) for a tile up to six steps ahead, found by
  `PadControls::aim` with PathFinder's own step checks but never leading round a wall. A closed door or gate in
  the way (a wall or scenery so named, with an Open option) is opened by its menu action, once a push.
- Targets (`PadTargets.cpp`): while a controller is in use the pointer is kept off the canvas, and
  `renderGameScene` calls `PadTargets::scene` where it would list what is under it. That puts the target's pick
  key through `MiniMenu::addEntries`, so its options, and what they send, are the game's. `PadDraw.cpp` draws
  for both renderers with the game's fonts, inside the viewport, which SD draws anew each frame.
- The sky cursor (`PadSky.cpp`): `updatePlayerCamera`, the height the camera looks at and the roofs taken away
  go by `PadSky::x()/y()`, which are the player's own place unless the marker is elsewhere. `PadSettings.cpp`
  keeps the mode in `gamepad.txt`; `PortFile.cpp` reads and writes that and `servers.txt`.
- The action queue (`PadQueue.cpp`), with the sky cursor only: an entry keeps its target's pick key and option,
  and `PadTargets::perform` finds both again when its turn comes. The server doesn't tell when an action is
  finished, so it is when the player hasn't moved, been animated or, in a fight, faced the other for 1.2 s. It
  waits while a window `closeWidget` would close is open.
- Interfaces (`PadFocus.cpp`): `renderComponent` tells it of each component, and it keeps those for which
  `MiniMenu::addComponentEntries` lists something or that have a click script, less what a later window covers.
  One has the focus, and the pointer is held on it unseen, so hover, options, clicks and drags are the game's. It
  enters by itself when a window (`ComponentPointer` type 0) opens. In SD, where it draws is marked dirty.
- `PadKeys.cpp` (the keyboard) puts keys in `Keyboard`'s own queue, and opens for the client scripts 108 to 110,
  with which the server asks for text. `PadWheel.cpp` finds the side tabs by their buttons' names, the same in
  every layout. A shortcut is a component and an item id in `gamepad.txt`, run through `MiniMenu`.
- `Gamepad::Button` is what a button does, by its usual name; `Gamepad::assign` says which one on the controller
  that is, and prompts name that one. `PadSettings.cpp` keeps this and the rest of F10's Gamepad page.
- `GameShell::renderDelta` is the real time since the last frame while one is drawn. With the frame limiter's
  catching up it had been the time since that frame was due, which made the arrow keys turn the camera too fast.
- **Next:** no `RT4_NOT_PORTED` body is left. Not yet tried: a full-screen size other than the
  desktop's, the custom cursors in game, and a session on a real server.
- `test_sound` also renders every song of archive 6 with `MidiPcmStream` (the title song for 30 s,
  the others for 2 s, mono 22050 Hz) and matches Java's PCM hash per second on all 668.
- `test_sound` (sound530) passes: every Vorbis and synth sound matches the Java client. The Vorbis
  failure was a java2cpp bug: constructors wrote allocation-style field initializers (which include
  static calls such as `VorbisSound.readBits(16)`) before the other initializers, so `VorbisResidue`
  read `classBook` before `partitionSize`. Translated constructors now run every instance field
  initializer in declaration order (this also reordered `MidiPcmStream`'s `instrumentCache`).
