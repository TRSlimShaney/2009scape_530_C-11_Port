// The phrases of the client itself, in the player's language. Interfaces bring their own text.
#ifndef RT4_LOCALIZEDTEXT_H
#define RT4_LOCALIZEDTEXT_H

#include "core/Text.h"

namespace rt4 {

class LocalizedText {
public:
    static int languageId(const Text& code);  // of en, de, fr or pt; -1 for another
    static void setLanguage(int languageId);  // 0 English, 1 German, 2 French

    static Text ATTACK;
    static Text ATTEMPT_TO_REESTABLISH;
    static Text CANCEL;
    static Text CHATCOL0;
    static Text CHATCOL1;
    static Text CHATCOL2;
    static Text CHATCOL3;
    static Text CHATCOL4;
    static Text CHATCOL5;
    static Text CHATCOL6;
    static Text CHATCOL7;
    static Text CHATCOL8;
    static Text CHATCOL9;
    static Text CHATCOL10;
    static Text CHATCOL11;
    static Text CHATEFFECT1;
    static Text CHATEFFECT2;
    static Text CHATEFFECT3;
    static Text CHATEFFECT4;
    static Text CHATEFFECT5;
    static Text CHECKING_FOR_UPDATES;
    static Text CHOOSE_OPTION;
    static Text CLOSE;
    static Text CONLOST;
    static Text CONTINUE;
    static Text DROP;
    static Text EXAMINE;
    static Text FACEHERE;
    static Text FRIENDCANTADDSELF;
    static Text FRIENDLISTDUPE;
    static Text FRIENDLISTFULL;
    static Text FRIENDLOGIN;
    static Text FRIENDLOGOUT;
    static Text GAME0_LOADING;
    static Text HIDDEN;
    static Text IGNORECANTADDSELF;
    static Text IGNORELISTDUPE;
    static Text IGNORELISTFULL;
    static Text LENT_ITEM_RETURN;
    static Text LEVEL;
    static Text LOADING;
    static Text LOADINGDOTDOTDOT;
    static Text MAINLOAD0;
    static Text MAINLOAD0B;
    static Text MAINLOAD10B;
    static Text MAINLOAD30;
    static Text MAINLOAD30B;
    static Text MAINLOAD40B;
    static Text MAINLOAD45B;
    static Text MAINLOAD50;
    static Text MAINLOAD50B;
    static Text MAINLOAD60;
    static Text MAINLOAD60B;
    static Text MAINLOAD65B;
    static Text MAINLOAD70;
    static Text MAINLOAD70B;
    static Text MAINLOAD80;
    static Text MAINLOAD80B;
    static Text MAINLOAD90;
    static Text MAINLOAD90B;
    static Text MAINLOAD110B;
    static Text MAINLOAD120;
    static Text MAINLOAD120B;
    static Text MAINLOAD130;
    static Text MAINLOAD130B;
    static Text MAINLOAD135;
    static Text MAINLOAD135B;
    static Text MAINLOAD140;
    static Text MAINLOAD150B;
    static Text MEMBERS_OBJECT;
    static Text MILLION;
    static Text MILLION_SHORT;
    static Text MINISEPARATOR;
    static Text MOREOPTIONS;
    static Text OK;
    static Text PLEASEWAIT;
    static Text RATING;
    static Text REMOVEFRIEND;
    static Text REMOVEIGNORE;
    static Text REMOVESOCIAL1;
    static Text REMOVESOCIAL2;
    static Text SELECT;
    static Text SKILL;
    static Text TAKE;
    static Text THOUSAND;
    static Text THOUSAND_SHORT;
    static Text TRADEREQ;
    static Text UNABLETOFIND;
    static Text USE;
    static Text WALKHERE;
    static Text STABLE_CHATCOL0;
    static Text STABLE_CHATCOL1;
    static Text STABLE_CHATCOL2;
    static Text STABLE_CHATCOL3;
    static Text STABLE_CHATCOL4;
    static Text STABLE_CHATCOL5;
    static Text STABLE_CHATCOL6;
    static Text STABLE_CHATCOL7;
    static Text STABLE_CHATCOL8;
    static Text STABLE_CHATCOL9;
    static Text STABLE_CHATCOL10;
    static Text STABLE_CHATCOL11;
    static Text STABLE_CHATEFFECT1;
    static Text STABLE_CHATEFFECT2;
    static Text STABLE_CHATEFFECT3;
    static Text STABLE_CHATEFFECT4;
    static Text STABLE_CHATEFFECTC5;
};

} // namespace rt4

#endif
