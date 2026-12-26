// The fields of the config types, as tools/java-oracle/ConfigOracle.java prints them.

static void dump_ParamType(std::string& s, const rt4::Ref<rt4::ParamType>& o) {
    s += " defaultInt="; fmt(s, o->defaultInt);
    s += " defaultString="; fmt(s, o->defaultString);
    s += " type="; fmt(s, o->type);
}

static void dump_FloType(std::string& s, const rt4::Ref<rt4::FloType>& o) {
    s += " baseColor="; fmt(s, o->baseColor);
    s += " blendTexture="; fmt(s, o->blendTexture);
    s += " castsShadow="; fmt(s, o->castsShadow);
    s += " occludeUnderlay="; fmt(s, o->occludeUnderlay);
    s += " secondaryColor="; fmt(s, o->secondaryColor);
    s += " texture="; fmt(s, o->texture);
    s += " textureBrightness="; fmt(s, o->textureBrightness);
    s += " textureScale="; fmt(s, o->textureScale);
    s += " waterColor="; fmt(s, o->waterColor);
    s += " waterOpacity="; fmt(s, o->waterOpacity);
}

static void dump_FluType(std::string& s, const rt4::Ref<rt4::FluType>& o) {
    s += " blockShadow="; fmt(s, o->blockShadow);
    s += " chroma="; fmt(s, o->chroma);
    s += " color="; fmt(s, o->color);
    s += " lightness="; fmt(s, o->lightness);
    s += " saturation="; fmt(s, o->saturation);
    s += " texture="; fmt(s, o->texture);
    s += " textureScale="; fmt(s, o->textureScale);
    s += " weightedHue="; fmt(s, o->weightedHue);
}

static void dump_IdkType(std::string& s, const rt4::Ref<rt4::IdkType>& o) {
    s += " disable="; fmt(s, o->disable);
    s += " feature="; fmt(s, o->feature);
    s += " head="; fmt(s, o->headModels);
    s += " model="; fmt(s, o->models);
    s += " recol_d="; fmt(s, o->colors.to);
    s += " recol_s="; fmt(s, o->colors.from);
    s += " retex_d="; fmt(s, o->colors.texturesTo);
    s += " retex_s="; fmt(s, o->colors.texturesFrom);
}

static void dump_LocType(std::string& s, const rt4::Ref<rt4::LocType>& o) {
    s += " active="; fmt(s, o->active);
    s += " allowrandomizedanimation="; fmt(s, o->allowrandomizedanimation);
    s += " ambient="; fmt(s, o->ambient);
    s += " anim="; fmt(s, o->anim);
    s += " bgsound="; fmt(s, o->bgsound);
    s += " bgsoundmax="; fmt(s, o->bgsoundmax);
    s += " bgsoundmin="; fmt(s, o->bgsoundmin);
    s += " bgsoundrange="; fmt(s, o->bgsoundrange);
    s += " bgsounds="; fmt(s, o->bgsounds);
    s += " blockrange="; fmt(s, o->blockrange);
    s += " blocksides="; fmt(s, o->blocksides);
    s += " blockwalk="; fmt(s, o->blockwalk);
    s += " breakroutefinding="; fmt(s, o->breakroutefinding);
    s += " castshadow="; fmt(s, o->castshadow);
    s += " clipped="; fmt(s, o->clipped);
    s += " computeVertexColors="; fmt(s, o->computeVertexColors);
    s += " contrast="; fmt(s, o->contrast);
    s += " cursor1="; fmt(s, o->cursor1);
    s += " cursor1Op="; fmt(s, o->cursor1Op);
    s += " cursor2="; fmt(s, o->cursor2);
    s += " cursor2Op="; fmt(s, o->cursor2Op);
    s += " dynamic="; fmt(s, o->dynamic);
    s += " forcedecor="; fmt(s, o->forcedecor);
    s += " hasanimation="; fmt(s, o->hasanimation);
    s += " hillskewAmount="; fmt(s, o->hillskewAmount);
    s += " hillskewType="; fmt(s, o->hillskewType);
    s += " id="; fmt(s, o->id);
    s += " interactable="; fmt(s, o->interactable);
    s += " length="; fmt(s, o->length);
    s += " mapSceneAngleOffset="; fmt(s, o->mapSceneAngleOffset);
    s += " mapSceneRotated="; fmt(s, o->mapSceneRotated);
    s += " mapfunction="; fmt(s, o->mapfunction);
    s += " mapscene="; fmt(s, o->mapscene);
    s += " members="; fmt(s, o->members);
    s += " mirror="; fmt(s, o->mirror);
    s += " models="; fmt(s, o->models);
    s += " multiLocVarbit="; fmt(s, o->variants.varbit);
    s += " multiLocVarp="; fmt(s, o->variants.varp);
    s += " multiLocs="; fmt(s, o->variants.ids);
    s += " name="; fmt(s, o->name);
    s += " occlude="; fmt(s, o->occlude);
    s += " ops="; fmt(s, o->ops);
    s += " params="; fmt(s, o->params);
    s += " recol_d="; fmt(s, o->colors.to);
    s += " recol_p="; fmt(s, o->colors.palette);
    s += " recol_s="; fmt(s, o->colors.from);
    s += " render="; fmt(s, o->render);
    s += " resizex="; fmt(s, o->resizex);
    s += " resizey="; fmt(s, o->resizey);
    s += " resizez="; fmt(s, o->resizez);
    s += " retex_d="; fmt(s, o->colors.texturesTo);
    s += " retex_s="; fmt(s, o->colors.texturesFrom);
    s += " shapes="; fmt(s, o->shapes);
    s += " supportitems="; fmt(s, o->supportitems);
    s += " walloff="; fmt(s, o->walloff);
    s += " width="; fmt(s, o->width);
    s += " xoff="; fmt(s, o->xoff);
    s += " yoff="; fmt(s, o->yoff);
    s += " zoff="; fmt(s, o->zoff);
}

static void dump_NpcType(std::string& s, const rt4::Ref<rt4::NpcType>& o) {
    s += " ambient="; fmt(s, o->ambient);
    s += " attackCursor="; fmt(s, o->attackCursor);
    s += " bastypeid="; fmt(s, o->bastypeid);
    s += " combatLevel="; fmt(s, o->combatLevel);
    s += " contrast="; fmt(s, o->contrast);
    s += " crawlSound="; fmt(s, o->crawlSound);
    s += " cursor1="; fmt(s, o->cursor1);
    s += " cursor1Op="; fmt(s, o->cursor1Op);
    s += " cursor2="; fmt(s, o->cursor2);
    s += " cursor2Op="; fmt(s, o->cursor2Op);
    s += " hasshadow="; fmt(s, o->hasshadow);
    s += " headicon="; fmt(s, o->headicon);
    s += " headmodels="; fmt(s, o->headModels);
    s += " hitBarId="; fmt(s, o->hitBarId);
    s += " iconHeight="; fmt(s, o->iconHeight);
    s += " id="; fmt(s, o->id);
    s += " idleSound="; fmt(s, o->idleSound);
    s += " interactive="; fmt(s, o->interactive);
    s += " loginscreenproperties="; fmt(s, o->loginscreenproperties);
    s += " minimapdisplay="; fmt(s, o->minimapdisplay);
    s += " minimapmarkerobjectentry="; fmt(s, o->minimapmarkerobjectentry);
    s += " modelIndices="; fmt(s, o->models);
    s += " modelTransformCache="; fmt(s, rt4::Array<rt4::Array<int>>());  // is worked out now
    s += " modeloffsets="; fmt(s, o->modelOffsets);
    s += " multiNpcVarbit="; fmt(s, o->variants.varbit);
    s += " multiNpcVarp="; fmt(s, o->variants.varp);
    s += " multiNpcs="; fmt(s, o->variants.ids);
    s += " name="; fmt(s, o->name);
    s += " ops="; fmt(s, o->ops);
    s += " params="; fmt(s, o->params);
    s += " recol_d="; fmt(s, o->colors.to);
    s += " recol_p="; fmt(s, o->colors.palette);
    s += " recol_s="; fmt(s, o->colors.from);
    s += " resizeX="; fmt(s, o->resizeX);
    s += " resizeY="; fmt(s, o->resizeY);
    s += " retex_d="; fmt(s, o->colors.texturesTo);
    s += " retex_s="; fmt(s, o->colors.texturesFrom);
    s += " rotationflag="; fmt(s, o->rotationflag);
    s += " rotationspeed="; fmt(s, o->rotationspeed);
    s += " runSound="; fmt(s, o->runSound);
    s += " shadowcolor1="; fmt(s, o->shadowcolor1);
    s += " shadowcolor2="; fmt(s, o->shadowcolor2);
    s += " shadowcolormodifier1="; fmt(s, o->shadowcolormodifier1);
    s += " shadowcolormodifier2="; fmt(s, o->shadowcolormodifier2);
    s += " size="; fmt(s, o->size);
    s += " soundRadius="; fmt(s, o->soundRadius);
    s += " spawndirection="; fmt(s, o->spawndirection);
    s += " toprenderpriority="; fmt(s, o->toprenderpriority);
    s += " walkSound="; fmt(s, o->walkSound);
}

static void dump_ObjType(std::string& s, const rt4::Ref<rt4::ObjType>& o) {
    s += " ambient="; fmt(s, o->ambient);
    s += " certlink="; fmt(s, o->certlink);
    s += " certtemplate="; fmt(s, o->certtemplate);
    s += " contrast="; fmt(s, o->contrast);
    s += " cost="; fmt(s, o->cost);
    s += " countco="; fmt(s, o->countco);
    s += " countobj="; fmt(s, o->countobj);
    s += " cursor1="; fmt(s, o->cursor1);
    s += " cursor1Op="; fmt(s, o->cursor1Op);
    s += " cursor2="; fmt(s, o->cursor2);
    s += " cursor2Op="; fmt(s, o->cursor2Op);
    s += " dummyItem="; fmt(s, o->dummyItem);
    s += " id="; fmt(s, o->id);
    s += " iops="; fmt(s, o->iops);
    s += " lentLink="; fmt(s, o->lentLink);
    s += " lentTemplate="; fmt(s, o->lentTemplate);
    s += " manWearXOff="; fmt(s, o->man.x);
    s += " manWearYOff="; fmt(s, o->man.y);
    s += " manWearZOff="; fmt(s, o->man.z);
    s += " manhead="; fmt(s, o->man.head[0]);
    s += " manhead2="; fmt(s, o->man.head[1]);
    s += " manwear="; fmt(s, o->man.body[0]);
    s += " manwear2="; fmt(s, o->man.body[1]);
    s += " manwear3="; fmt(s, o->man.body[2]);
    s += " members="; fmt(s, o->members);
    s += " model="; fmt(s, o->model);
    s += " name="; fmt(s, o->name);
    s += " ops="; fmt(s, o->ops);
    s += " params="; fmt(s, o->params);
    s += " recol_d="; fmt(s, o->colors.to);
    s += " recol_p="; fmt(s, o->colors.palette);
    s += " recol_s="; fmt(s, o->colors.from);
    s += " resizeX="; fmt(s, o->resizeX);
    s += " resizeY="; fmt(s, o->resizeY);
    s += " resizeZ="; fmt(s, o->resizeZ);
    s += " retex_d="; fmt(s, o->colors.texturesTo);
    s += " retex_s="; fmt(s, o->colors.texturesFrom);
    s += " stackable="; fmt(s, o->stackable);
    s += " stockMarket="; fmt(s, o->stockMarket);
    s += " team="; fmt(s, o->team);
    s += " womanWearXOff="; fmt(s, o->woman.x);
    s += " womanWearYOff="; fmt(s, o->woman.y);
    s += " womanWearZOff="; fmt(s, o->woman.z);
    s += " womanhead="; fmt(s, o->woman.head[0]);
    s += " womanhead2="; fmt(s, o->woman.head[1]);
    s += " womanwear="; fmt(s, o->woman.body[0]);
    s += " womanwear2="; fmt(s, o->woman.body[1]);
    s += " womanwear3="; fmt(s, o->woman.body[2]);
    s += " xAngle2D="; fmt(s, o->xAngle2D);
    s += " xOffset2D="; fmt(s, o->xOffset2D);
    s += " yAngle2D="; fmt(s, o->yAngle2D);
    s += " yOffset2D="; fmt(s, o->yOffset2D);
    s += " zAngle2D="; fmt(s, o->zAngle2D);
    s += " zoom2d="; fmt(s, o->zoom2d);
}

static void dump_StructType(std::string& s, const rt4::Ref<rt4::StructType>& o) {
    s += " params="; fmt(s, o->params);
}

static void dump_SeqType(std::string& s, const rt4::Ref<rt4::SeqType>& o) {
    s += " exactmove="; fmt(s, o->exactmove);
    s += " frameDelay="; fmt(s, o->frameDelay);
    s += " framegroup="; fmt(s, o->framegroup);
    s += " frames="; fmt(s, o->frames);
    s += " frameset="; fmt(s, o->frameset);
    s += " hasModelTransforms="; fmt(s, o->hasModelTransforms);
    s += " id="; fmt(s, o->id);
    s += " looptype="; fmt(s, o->looptype);
    s += " mainhand="; fmt(s, o->mainhand);
    s += " movetype="; fmt(s, o->movetype);
    s += " offhand="; fmt(s, o->offhand);
    s += " priority="; fmt(s, o->priority);
    s += " replaycount="; fmt(s, o->replaycount);
    s += " replayoff="; fmt(s, o->replayoff);
    s += " soundeffect="; fmt(s, o->soundeffect);
    s += " stretches="; fmt(s, o->stretches);
    s += " tween="; fmt(s, o->tween);
    s += " updateShadows="; fmt(s, o->updateShadows);
}

static rt4::Array<rt4::Array<int>> partPlaces(const rt4::BasType& bas) {
    rt4::Array<rt4::Array<int>> places;
    for (int i = 0; i < 12; i++) {
        const rt4::BasType::Part& part = bas.parts[i];
        if (!part.isPlaced) continue;
        if (places == nullptr) places = rt4::Array<rt4::Array<int>>(12);
        places[i] = rt4::Array<int>{part.x, part.y, part.z, part.angleX, part.angleY, part.angleZ};
    }
    return places;
}

static void dump_BasType(std::string& s, const rt4::Ref<rt4::BasType>& o) {
    s += " idleAnimationId="; fmt(s, o->idle);
    s += " modelRotateTranslate="; fmt(s, partPlaces(*o));
    s += " movementAcceleration="; fmt(s, o->acceleration);
    s += " pitchAcceleration="; fmt(s, o->pitch.acceleration);
    s += " pitchMaxSpeed="; fmt(s, o->pitch.maxSpeed);
    s += " pitchTargetAngle="; fmt(s, o->pitch.angle);
    s += " rollAcceleration="; fmt(s, o->roll.acceleration);
    s += " rollMaxSpeed="; fmt(s, o->roll.maxSpeed);
    s += " rollTargetAngle="; fmt(s, o->roll.angle);
    s += " runAnimationId="; fmt(s, o->run.ahead);
    s += " runCCWTurnAnimationId="; fmt(s, o->run.left);
    s += " runCWTurnAnimationId="; fmt(s, o->run.right);
    s += " runFullTurnAnimationId="; fmt(s, o->run.back);
    s += " slowWalkAnimationId="; fmt(s, o->crawl.ahead);
    s += " slowWalkCCWTurnAnimationId="; fmt(s, o->crawl.left);
    s += " slowWalkCWTurnAnimationId="; fmt(s, o->crawl.right);
    s += " slowWalkFullTurnAnimationId="; fmt(s, o->crawl.back);
    s += " standingCCWTurn="; fmt(s, o->turnLeft);
    s += " standingCWTurn="; fmt(s, o->turnRight);
    s += " terrainAlignDepth="; fmt(s, o->groundLength);
    s += " terrainAlignWidth="; fmt(s, o->groundWidth);
    s += " walkAnimation="; fmt(s, o->walk.ahead);
    s += " walkCCWTurnAnimationId="; fmt(s, o->walk.left);
    s += " walkCWTurnAnimationId="; fmt(s, o->walk.right);
    s += " walkFullTurnAnimationId="; fmt(s, o->walk.back);
    s += " yawAcceleration="; fmt(s, o->yaw.acceleration);
    s += " yawMaxSpeed="; fmt(s, o->yaw.maxSpeed);
}

static void dump_SpotAnimType(std::string& s, const rt4::Ref<rt4::SpotAnimType>& o) {
    s += " alignToTerrain="; fmt(s, o->alignToTerrain);
    s += " ambient="; fmt(s, o->ambient);
    s += " angle="; fmt(s, o->angle);
    s += " contrast="; fmt(s, o->contrast);
    s += " id="; fmt(s, o->id);
    s += " modelId="; fmt(s, o->modelId);
    s += " recol_d="; fmt(s, o->colors.to);
    s += " recol_s="; fmt(s, o->colors.from);
    s += " resizeXZ="; fmt(s, o->resizeXZ);
    s += " resizeY="; fmt(s, o->resizeY);
    s += " retex_d="; fmt(s, o->colors.texturesTo);
    s += " retex_s="; fmt(s, o->colors.texturesFrom);
    s += " seqId="; fmt(s, o->seqId);
}

static void dump_VarbitType(std::string& s, const rt4::Ref<rt4::VarbitType>& o) {
    s += " baseVar="; fmt(s, o->baseVar);
    s += " endBit="; fmt(s, o->endBit);
    s += " startBit="; fmt(s, o->startBit);
}

static void dump_VarpType(std::string& s, const rt4::Ref<rt4::VarpType>& o) {
    s += " clientCode="; fmt(s, o->clientCode);
}

static void dump_InvType(std::string& s, const rt4::Ref<rt4::InvType>& o) {
    s += " size="; fmt(s, o->size);
}

static void dump_EnumType(std::string& s, const rt4::Ref<rt4::EnumType>& o) {
    s += " defaultInt="; fmt(s, o->defaultInt);
    s += " defaultString="; fmt(s, o->defaultString);
    s += " inverseTable=null";
    s += " keyType="; fmt(s, o->keyType);
    s += " table="; dumpTable(s, *o);
    s += " valueType="; fmt(s, o->valueType);
}

static void dump_QuickChatPhraseType(std::string& s, const rt4::Ref<rt4::QuickChatPhraseType>& o) {
    s += " automaticResponses="; fmt(s, o->automaticResponses);
    s += " dynamicCommandParams="; fmtLists(s, o->dynamicCommandParams);
    s += " dynamicCommandTypes="; fmt(s, o->dynamicCommandTypes);
    s += " searchable="; fmt(s, o->searchable);
    s += " textSegments="; fmt(s, o->textSegments);
}

static void dump_QuickChatCatType(std::string& s, const rt4::Ref<rt4::QuickChatCatType>& o) {
    s += " description="; fmt(s, o->description);
    s += " phraseShortcuts="; fmt(s, o->phraseShortcuts);
    s += " phrases="; fmt(s, o->phrases);
    s += " subcategories="; fmt(s, o->subcategories);
    s += " subcategoryShortcuts="; fmt(s, o->subcategoryShortcuts);
}

static void dump_LightType(std::string& s, const rt4::Ref<rt4::LightType>& o) {
    s += " alphaMax="; fmt(s, o->alphaMax);
    s += " alphaMin="; fmt(s, o->alphaMin);
    s += " flickerSpeed="; fmt(s, o->flickerSpeed);
    s += " flickerType="; fmt(s, o->flickerType);
}

static void dump_CursorType(std::string& s, const rt4::Ref<rt4::CursorType>& o) {
    s += " hotSpotX="; fmt(s, o->hotSpotX);
    s += " hotSpotY="; fmt(s, o->hotSpotY);
    s += " spriteId="; fmt(s, o->spriteId);
}

static void dump_MsiType(std::string& s, const rt4::Ref<rt4::MsiType>& o) {
    s += " spriteId="; fmt(s, o->spriteId);
    s += " stretchToTile="; fmt(s, o->stretchToTile);
    s += " tintColor="; fmt(s, o->tintColor);
}
