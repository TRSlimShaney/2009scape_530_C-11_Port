# Porting status

One row per Java class (PORTING_PLAN.md section 5). `java2cpp` created this file once and never rewrites it.
Columns: skeleton generated, bodies (translated / total callables at generation), compiles, tested against the oracle, reviewed.

| Class | Skeleton | Bodies | Compiles | Tested | Reviewed |
|---|---|---|---|---|---|
| AbstractWorld | yes | 2/6 | yes |  |  |
| AnimBase | yes | 2/2 | yes |  |  |
| AnimFrame | yes | 3/3 | yes |  |  |
| AnimFrameset | yes | 5/5 | yes |  |  |
| AreaSound | yes | 2/3 | yes |  |  |
| AreaSoundManager | yes | 3/11 | yes |  |  |
| ArrayUtils | yes | 21/21 | yes |  |  |
| AttachLocRequest | yes | 3/5 | yes |  |  |
| AudioChannel | yes | 9/19 | yes |  |  |
| AudioSource | yes | 1/1 | yes |  |  |
| AudioThread | yes | 2/3 | yes |  |  |
| BasType | yes | 6/6 | yes |  |  |
| BasTypeList | yes | 8/8 | yes |  |  |
| Base37 | yes | 4/4 | yes | yes |  |
| BrokenInputStream | yes | 2/3 | yes |  |  |
| BrokenOutputStream | yes | 2/3 | yes |  |  |
| BrowserControl | yes | 5/5 | yes |  |  |
| Buffer | yes | 65/66 | yes | yes |  |
| BufferedFile | yes | 11/11 | yes | yes |  |
| BufferedImageFrameBuffer | yes | 2/5 | yes |  |  |
| BufferedSocket | yes | 1/11 | yes |  |  |
| ByteArray | yes | 5/5 | yes | yes |  |
| ByteArrayNode | yes | 2/2 | yes |  |  |
| ByteArrayNodeSecondary | yes | 2/2 | yes |  |  |
| Bzip2DState | yes | 2/2 | yes | yes |  |
| Bzip2Decompressor | yes | 11/11 | yes | yes |  |
| Cache | yes | 7/7 | yes | yes |  |
| Camera | yes | 3/12 | yes |  |  |
| ChangeLocRequest | yes | 3/8 | yes |  |  |
| CharUtils | yes | 2/8 | yes |  |  |
| Chat | yes | 3/6 | yes |  |  |
| Cheat | yes | 3/6 | yes |  |  |
| ClanChat | yes | 2/5 | yes |  |  |
| ClanMember | yes | 2/2 | yes |  |  |
| ClientProt | yes | 2/8 | yes |  |  |
| ClientScript | yes | 2/2 | yes |  |  |
| ClientScriptList | yes | 3/4 | yes |  |  |
| CollisionMap | yes | 1/18 | yes |  |  |
| ColorImageCache | yes | 6/6 | yes |  |  |
| ColorImageCacheEntry | yes | 2/2 | yes |  |  |
| ColorUtils | yes | 12/12 | yes |  |  |
| Component | yes | 3/18 | yes |  |  |
| ComponentPointer | yes | 2/2 | yes |  |  |
| CreateManager | yes | 2/6 | yes |  |  |
| Cross | yes | 2/2 | yes |  |  |
| Cs1ScriptRunner | yes | 3/17 | yes |  |  |
| CursorManager | yes | 1/5 | yes |  |  |
| CursorType | yes | 5/5 | yes |  |  |
| CursorTypeList | yes | 8/8 | yes |  |  |
| DateUtil | yes | 2/4 | yes |  |  |
| DeadClass | yes | 3/3 | yes |  |  |
| DelayedStateChange | yes | 2/36 | yes |  |  |
| DirectByteArray | yes | 4/4 | yes | yes |  |
| DisplayMode | yes | 2/9 | yes |  |  |
| Entity | yes | 5/5 | yes |  |  |
| EnumStringEntry | yes | 2/2 | yes |  |  |
| EnumType | yes | 11/11 | yes |  |  |
| EnumTypeList | yes | 7/7 | yes |  |  |
| Environment | yes | 1/3 | yes |  |  |
| Equipment | yes | 2/3 | yes |  |  |
| FileOnDisk | yes | 9/9 | yes | yes |  |
| Find | yes | 2/6 | yes |  |  |
| Flames | yes | 3/10 | yes |  |  |
| FloType | yes | 5/5 | yes |  |  |
| FloTypeList | yes | 8/8 | yes |  |  |
| FluType | yes | 5/5 | yes |  |  |
| FluTypeList | yes | 8/8 | yes |  |  |
| FogManager | yes | 7/18 | yes |  |  |
| Font | yes | 32/32 | yes |  |  |
| FontMetricsList | yes | 4/4 | yes |  |  |
| Fonts | yes | 5/6 | yes |  |  |
| FractalNoiseGenerator | yes | 6/6 | yes |  |  |
| FractalNoiseTexture | yes | 4/4 | yes |  |  |
| FrameBuffer | yes | 2/4 | yes |  |  |
| FriendsList | yes | 3/8 | yes |  |  |
| FullScreenManager | yes | 1/6 | yes |  |  |
| GameCanvas | yes | 2/4 | yes |  |  |
| GameShell | yes | 10/43 | yes |  |  |
| GlAlphaSprite | yes | 3/4 | yes |  |  |
| GlBoundingBox | yes | 2/2 | yes |  |  |
| GlBuffer | yes | 2/2 | yes |  |  |
| GlCleaner | yes | 3/9 | yes |  |  |
| GlFont | yes | 2/9 | yes |  |  |
| GlIndexedSprite | yes | 1/8 | yes |  |  |
| GlModel | yes | 3/61 | yes |  |  |
| GlModelRecoloring | yes | 2/2 | yes |  |  |
| GlRaster | yes | 2/15 | yes |  |  |
| GlRenderer | yes | 5/45 | yes |  |  |
| GlSolidColorTexture | yes | 1/4 | yes |  |  |
| GlSprite | yes | 1/19 | yes |  |  |
| GlTexture | yes | 6/8 | yes |  |  |
| GlTile | yes | 2/8 | yes |  |  |
| GlVertexBufferObject | yes | 1/9 | yes |  |  |
| GlobalConfig | yes | 2/3 | yes |  |  |
| GlobalJsonConfig | yes | 2/3 | yes |  |  |
| GoSubFrame | yes | 2/2 | yes |  |  |
| GroundDecor | yes | 2/2 | yes |  |  |
| GzipDecompressor | yes | 4/4 | yes | yes |  |
| HardReferenceNode | yes | 4/4 | yes |  |  |
| HashTable | yes | 11/11 | yes | yes |  |
| HashTableIterator | yes | 4/4 | yes | yes |  |
| HintArrowManager | yes | 3/7 | yes |  |  |
| HitBarList | yes | 3/3 | yes |  |  |
| HookRequest | yes | 2/2 | yes |  |  |
| HuffmanCodec | yes | 1/4 | yes |  |  |
| IdkType | yes | 8/8 | yes |  |  |
| IdkTypeList | yes | 8/8 | yes |  |  |
| IgnoreList | yes | 3/6 | yes |  |  |
| ImageProducerFrameBuffer | yes | 4/13 | yes |  |  |
| IndexedSprite | yes | 2/2 | yes |  |  |
| IntHashTable | yes | 3/3 | yes | yes |  |
| IntNode | yes | 3/3 | yes |  |  |
| IntUtils | yes | 9/9 | yes |  |  |
| InterfaceList | yes | 3/41 | yes |  |  |
| Inv | yes | 3/15 | yes |  |  |
| InvType | yes | 4/4 | yes |  |  |
| InvTypeList | yes | 5/5 | yes |  |  |
| IsaacRandom | yes | 5/5 | yes | yes |  |
| JagString | yes | 62/69 | yes | yes |  |
| JavaAudioChannel | yes | 2/8 | yes |  |  |
| JavaMouseWheel | yes | 2/6 | yes |  |  |
| Js5 | yes | 32/32 | yes | yes |  |
| Js5CacheQueue | yes | 1/8 | yes |  |  |
| Js5CacheRequest | yes | 2/4 | yes |  |  |
| Js5CachedResourceProvider | yes | 2/15 | yes |  |  |
| Js5Compression | yes | 4/4 | yes | yes |  |
| Js5GlTextureProvider | yes | 21/21 | yes |  |  |
| Js5Index | yes | 3/3 | yes | yes |  |
| Js5MasterIndex | yes | 1/6 | yes |  |  |
| Js5NetQueue | yes | 2/15 | yes |  |  |
| Js5NetRequest | yes | 2/4 | yes |  |  |
| Js5QuickChatCommandDecoder | yes | 2/3 | yes |  |  |
| Js5Request | yes | 2/2 | yes |  |  |
| Js5ResourceProvider | yes | 2/2 | yes |  |  |
| Keyboard | yes | 4/17 | yes |  |  |
| LangUtils | yes | 3/4 | yes |  |  |
| Light | yes | 1/8 | yes |  |  |
| LightMesh | yes | 2/7 | yes |  |  |
| LightType | yes | 4/4 | yes |  |  |
| LightTypeList | yes | 8/8 | yes |  |  |
| LightingManager | yes | 3/20 | yes |  |  |
| LinkedList | yes | 10/10 | yes | yes |  |
| LiquidMaterialRenderer | yes | 3/10 | yes |  |  |
| LoadingBar | yes | 2/3 | yes |  |  |
| LoadingBarAwt | yes | 2/4 | yes |  |  |
| Loc | yes | 4/12 | yes |  |  |
| LocEntity | yes | 2/2 | yes |  |  |
| LocType | yes | 16/16 | yes |  |  |
| LocTypeList | yes | 11/11 | yes |  |  |
| LocalizedText | yes | 6/6 | yes |  |  |
| LoginManager | yes | 3/25 | yes |  |  |
| LongNode | yes | 2/2 | yes |  |  |
| LruHashTable | yes | 7/7 | yes | yes |  |
| Map | yes | 1/5 | yes |  |  |
| MapChunk | yes | 2/3 | yes |  |  |
| MapElement | yes | 2/2 | yes |  |  |
| MapElementList | yes | 1/7 | yes |  |  |
| MapList | yes | 3/8 | yes |  |  |
| MapMarker | yes | 2/2 | yes |  |  |
| MaterialManager | yes | 2/14 | yes |  |  |
| MaterialRenderer | yes | 1/1 | yes |  |  |
| MathUtils | yes | 4/4 | yes |  |  |
| MidiDecoder | yes | 2/19 | yes |  |  |
| MidiInstrument | yes | 2/6 | yes |  |  |
| MidiNote | yes | 2/3 | yes |  |  |
| MidiNoteStream | yes | 3/9 | yes |  |  |
| MidiPcmStream | yes | 4/41 | yes |  |  |
| MidiPlayer | yes | 2/11 | yes |  |  |
| MidiTrackState | yes | 2/2 | yes |  |  |
| MillisTimer | yes | 2/5 | yes |  |  |
| MiniMap | yes | 3/12 | yes |  |  |
| MiniMenu | yes | 3/26 | yes |  |  |
| MixerListener | yes | 2/2 | yes |  |  |
| MixerPcmStream | yes | 3/15 | yes |  |  |
| Model | yes | 11/11 | yes |  |  |
| MonochromeImageCache | yes | 7/7 | yes |  |  |
| MonochromeImageCacheEntry | yes | 2/2 | yes |  |  |
| MonotonicClock | yes | 2/3 | yes |  |  |
| Mouse | yes | 5/18 | yes |  |  |
| MouseRecorder | yes | 1/3 | yes |  |  |
| MouseWheel | yes | 2/3 | yes |  |  |
| MsiType | yes | 5/5 | yes |  |  |
| MsiTypeList | yes | 8/8 | yes |  |  |
| MusicPlayer | yes | 2/4 | yes |  |  |
| NanoTimer | yes | 1/5 | yes |  |  |
| Node | yes | 4/4 | yes | yes |  |
| Npc | yes | 4/10 | yes |  |  |
| NpcList | yes | 3/10 | yes |  |  |
| NpcType | yes | 13/13 | yes |  |  |
| NpcTypeList | yes | 12/12 | yes |  |  |
| ObjStack | yes | 4/5 | yes |  |  |
| ObjStackEntity | yes | 2/2 | yes |  |  |
| ObjStackNode | yes | 2/2 | yes |  |  |
| ObjType | yes | 19/19 | yes |  |  |
| ObjTypeList | yes | 13/13 | yes |  |  |
| Occluder | yes | 2/3 | yes |  |  |
| OverheadChat | yes | 3/4 | yes |  |  |
| Packet | yes | 3/11 | yes |  |  |
| ParamType | yes | 5/5 | yes |  |  |
| ParamTypeList | yes | 5/5 | yes |  |  |
| ParticleNode | yes | 2/2 | yes |  |  |
| ParticleSystem | yes | 4/6 | yes |  |  |
| PathFinder | yes | 3/8 | yes |  |  |
| PathingEntity | yes | 6/14 | yes |  |  |
| PcmResampler | yes | 1/6 | yes |  |  |
| PcmSound | yes | 3/4 | yes |  |  |
| PcmStream | yes | 3/4 | yes |  |  |
| PerlinNoise | yes | 7/7 | yes |  |  |
| PerlinNoiseGenerator | yes | 6/6 | yes |  |  |
| PlainTile | yes | 2/2 | yes |  |  |
| Player | yes | 7/21 | yes |  |  |
| PlayerAppearance | yes | 3/16 | yes |  |  |
| PlayerList | yes | 3/4 | yes |  |  |
| PlayerSkillXpTable | yes | 2/3 | yes |  |  |
| Preferences | yes | 4/10 | yes |  |  |
| PrivilegedRequest | yes | 2/2 | yes |  |  |
| ProjAnim | yes | 3/8 | yes |  |  |
| ProjAnimNode | yes | 2/2 | yes |  |  |
| Protocol | yes | 3/30 | yes |  |  |
| QuickChatCatType | yes | 8/8 | yes |  |  |
| QuickChatCatTypeList | yes | 5/5 | yes |  |  |
| QuickChatCommandDecoder | yes | 1/1 | yes |  |  |
| QuickChatPhrase | yes | 2/2 | yes |  |  |
| QuickChatPhraseType | yes | 13/13 | yes |  |  |
| QuickChatPhraseTypeList | yes | 6/6 | yes |  |  |
| RandomUtils | yes | 4/4 | yes |  |  |
| Rasteriser | yes | 24/24 | yes |  |  |
| RawModel | yes | 42/42 | yes |  |  |
| ReferenceNode | yes | 2/2 | yes |  |  |
| ReferenceNodeFactory | yes | 4/4 | yes |  |  |
| ReflectionCheck | yes | 3/7 | yes |  |  |
| RidgedNoiseGenerator | yes | 6/6 | yes |  |  |
| RidgedNoiseTexture | yes | 4/4 | yes |  |  |
| SceneGraph | yes | 2/81 | yes |  |  |
| Scenery | yes | 2/2 | yes |  |  |
| ScriptRunner | yes | 4/38 | yes |  |  |
| SecondaryHashTable | yes | 2/2 | yes |  |  |
| SecondaryLinkedList | yes | 9/9 | yes | yes |  |
| SecondaryNode | yes | 3/3 | yes | yes |  |
| SeqType | yes | 10/10 | yes |  |  |
| SeqTypeList | yes | 11/11 | yes |  |  |
| ServerActiveProperties | yes | 2/13 | yes |  |  |
| ServerProt | yes | 2/2 | yes |  |  |
| Shadow | yes | 2/6 | yes |  |  |
| ShadowManager | yes | 2/19 | yes |  |  |
| ShadowModelList | yes | 3/7 | yes |  |  |
| ShapedTile | yes | 2/3 | yes |  |  |
| SignLink | yes | 2/25 | yes |  |  |
| SignLinkAudioChannel | yes | 1/8 | yes |  |  |
| SlotAnimation | yes | 2/2 | yes |  |  |
| SoftLruHashTable | yes | 9/9 | yes |  |  |
| SoftReferenceNode | yes | 4/4 | yes |  |  |
| SoftReferenceNodeFactory | yes | 3/3 | yes |  |  |
| SoftwareAlphaSprite | yes | 17/17 | yes |  |  |
| SoftwareFont | yes | 10/10 | yes |  |  |
| SoftwareIndexedSprite | yes | 15/15 | yes |  |  |
| SoftwareModel | yes | 38/41 | yes |  |  |
| SoftwareRaster | yes | 26/26 | yes |  |  |
| SoftwareSprite | yes | 31/31 | yes |  |  |
| Song | yes | 2/5 | yes |  |  |
| Sound | yes | 2/2 | yes |  |  |
| SoundBank | yes | 2/6 | yes |  |  |
| SoundPcmStream | yes | 3/49 | yes |  |  |
| SoundPlayer | yes | 3/7 | yes |  |  |
| SpecularMaterialRenderer | yes | 2/8 | yes |  |  |
| SpotAnim | yes | 3/7 | yes |  |  |
| SpotAnimNode | yes | 2/2 | yes |  |  |
| SpotAnimType | yes | 5/5 | yes |  |  |
| SpotAnimTypeList | yes | 10/10 | yes |  |  |
| Sprite | yes | 3/3 | yes |  |  |
| SpriteLoader | yes | 27/27 | yes |  |  |
| Sprites | yes | 7/8 | yes |  |  |
| StockMarketManager | yes | 3/3 | yes |  |  |
| StockMarketOffer | yes | 2/5 | yes |  |  |
| StringInterface | yes | 1/1 | yes |  |  |
| StringNode | yes | 3/3 | yes | yes |  |
| StringUtils | yes | 3/5 | yes |  |  |
| StructType | yes | 6/6 | yes |  |  |
| StructTypeList | yes | 5/5 | yes |  |  |
| SynthEnvelope | yes | 1/6 | yes |  |  |
| SynthFilter | yes | 3/8 | yes |  |  |
| SynthInstrument | yes | 2/6 | yes |  |  |
| SynthSound | yes | 1/6 | yes |  |  |
| Texture | yes | 10/10 | yes |  |  |
| TextureOp | yes | 13/13 | yes |  |  |
| TextureOpBarkPattern | yes | 6/6 | yes |  |  |
| TextureOpBinary | yes | 4/4 | yes |  |  |
| TextureOpBoxBlur | yes | 5/5 | yes |  |  |
| TextureOpBrickwork | yes | 6/6 | yes |  |  |
| TextureOpBumpMap | yes | 6/6 | yes |  |  |
| TextureOpClamp | yes | 5/5 | yes |  |  |
| TextureOpColorFill | yes | 6/6 | yes |  |  |
| TextureOpColorGradient | yes | 7/7 | yes |  |  |
| TextureOpColorMultiply | yes | 4/4 | yes |  |  |
| TextureOpColorReplace | yes | 4/4 | yes |  |  |
| TextureOpCombine | yes | 5/5 | yes |  |  |
| TextureOpCurve | yes | 8/8 | yes |  |  |
| TextureOpDiamond | yes | 4/4 | yes |  |  |
| TextureOpEmboss | yes | 4/4 | yes |  |  |
| TextureOpFlip | yes | 5/5 | yes |  |  |
| TextureOpHorizontalGradient | yes | 3/3 | yes |  |  |
| TextureOpHslAdjust | yes | 6/6 | yes |  |  |
| TextureOpInterpolate | yes | 5/5 | yes |  |  |
| TextureOpInvert | yes | 5/5 | yes |  |  |
| TextureOpKaleidoscope | yes | 6/6 | yes |  |  |
| TextureOpLineScatter | yes | 5/5 | yes |  |  |
| TextureOpMandelbrot | yes | 4/4 | yes |  |  |
| TextureOpMonochrome | yes | 3/3 | yes |  |  |
| TextureOpMonochromeFill | yes | 5/5 | yes |  |  |
| TextureOpNoise | yes | 4/4 | yes |  |  |
| TextureOpNormalMap | yes | 4/4 | yes |  |  |
| TextureOpPerlinNoise | yes | 8/8 | yes |  |  |
| TextureOpPolarDistort | yes | 6/6 | yes |  |  |
| TextureOpRange | yes | 6/6 | yes |  |  |
| TextureOpShape | yes | 2/2 | yes |  |  |
| TextureOpShapeBezier | yes | 9/9 | yes |  |  |
| TextureOpShapeEllipse | yes | 17/17 | yes |  |  |
| TextureOpShapeLine | yes | 22/22 | yes |  |  |
| TextureOpShapeRasterizer | yes | 11/11 | yes |  |  |
| TextureOpShapeRect | yes | 6/6 | yes |  |  |
| TextureOpSprite | yes | 7/7 | yes |  |  |
| TextureOpSquareGrid | yes | 4/4 | yes |  |  |
| TextureOpStripes | yes | 6/6 | yes |  |  |
| TextureOpTexture | yes | 7/7 | yes |  |  |
| TextureOpTile | yes | 5/5 | yes |  |  |
| TextureOpTiledSprite | yes | 3/3 | yes |  |  |
| TextureOpVerticalGradient | yes | 3/3 | yes |  |  |
| TextureOpVoronoi | yes | 8/8 | yes |  |  |
| TextureOpWaveInterference | yes | 7/7 | yes |  |  |
| TextureOpWaveform | yes | 5/5 | yes |  |  |
| TextureProvider | yes | 1/1 | yes |  |  |
| ThreadUtils | yes | 2/4 | yes |  |  |
| Tile | yes | 1/2 | yes |  |  |
| Timer | yes | 2/3 | yes |  |  |
| TitleScreen | yes | 4/8 | yes |  |  |
| TracingException | yes | 2/6 | yes |  |  |
| TriangleNormal | yes | 2/2 | yes |  |  |
| UnderwaterMaterialRenderer | yes | 2/11 | yes |  |  |
| UnlitMaterialRenderer | yes | 4/6 | yes |  |  |
| VarbitType | yes | 4/4 | yes |  |  |
| VarbitTypeList | yes | 10/10 | yes |  |  |
| VarcDomain | yes | 3/3 | yes |  |  |
| VarpDomain | yes | 2/11 | yes |  |  |
| VarpType | yes | 4/4 | yes |  |  |
| VarpTypeList | yes | 8/8 | yes |  |  |
| VertexNormal | yes | 3/3 | yes |  |  |
| VorbisCodebook | yes | 1/6 | yes |  |  |
| VorbisFloor | yes | 2/10 | yes |  |  |
| VorbisMapping | yes | 1/2 | yes |  |  |
| VorbisResidue | yes | 1/3 | yes |  |  |
| VorbisSound | yes | 1/12 | yes |  |  |
| Wall | yes | 2/2 | yes |  |  |
| WallDecor | yes | 2/2 | yes |  |  |
| WaterMaterialRenderer | yes | 3/11 | yes |  |  |
| WaterfallMaterialRenderer | yes | 2/7 | yes |  |  |
| WordPack | yes | 4/5 | yes |  |  |
| World | yes | 2/3 | yes |  |  |
| WorldInfo | yes | 2/2 | yes |  |  |
| WorldList | yes | 3/15 | yes |  |  |
| WorldMap | yes | 3/38 | yes |  |  |
| WorldMapFont | yes | 9/12 | yes |  |  |
| client | yes | 3/30 | yes |  |  |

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
  `Rasteriser` compile but their 3D rendering has no oracle yet (Phase 3).

