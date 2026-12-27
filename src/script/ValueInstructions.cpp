// The instructions that work something out: sums, texts, dates, and what the cache knows.
#include <cmath>
#include <cstdint>
#include <limits>

#include "client/Client.h"
#include "core/Arithmetic.h"
#include "core/Array.h"
#include "core/Errors.h"
#include "config/EnumType.h"
#include "config/EnumTypeList.h"
#include "config/LocType.h"
#include "config/LocTypeList.h"
#include "config/NpcType.h"
#include "config/NpcTypeList.h"
#include "config/ObjType.h"
#include "config/ObjTypeList.h"
#include "config/ParamType.h"
#include "config/ParamTypeList.h"
#include "config/StructType.h"
#include "config/StructTypeList.h"
#include "core/CharUtils.h"
#include "core/DateUtil.h"
#include "core/MonotonicClock.h"
#include "core/StringUtils.h"
#include "graphics/Font.h"
#include "graphics/FontMetricsList.h"
#include "script/ScriptRun.h"
#include "ui/Find.h"
#include "world/Player.h"
#include "world/PlayerAppearance.h"
#include "world/PlayerList.h"

namespace rt4 {

namespace {

// ---- Numbers -----------------------------------------------------------------------------------

int power(int a, double exponent) { return a == 0 ? 0 : truncToInt(std::pow((double)a, exponent)); }

template <int (*SUM)(int, int)> void sum(ScriptRun& s) {
    const int* const n = s.numbers(2);
    s.push(SUM(n[0], n[1]));
}

int add(int a, int b) { return Wrapping(a) + b; }
int subtract(int a, int b) { return Wrapping(a) - b; }
int multiply(int a, int b) { return Wrapping(a) * b; }
int addPercent(int a, int percent) { return (int)((int64_t)a * percent / 100 + a); }
int setBit(int a, int bit) { return a | shl(1, bit); }
int clearBit(int a, int bit) { return a & ~shl(1, bit); }
int hasBit(int a, int bit) { return (a & shl(1, bit)) != 0 ? 1 : 0; }
int toPower(int a, int b) { return power(a, b); }
int root(int a, int b) { return a != 0 && b == 0 ? std::numeric_limits<int>::max() : power(a, 1.0 / b); }
int bitAnd(int a, int b) { return a & b; }
int bitOr(int a, int b) { return a | b; }
int smaller(int a, int b) { return a < b ? a : b; }
int larger(int a, int b) { return a > b ? a : b; }

const ScriptInstruction NUMBERS[] = {
    {4000, sum<add>},
    {4001, sum<subtract>},
    {4002, sum<multiply>},
    {4003, sum<divide>},
    {4004, [](ScriptRun& s) { s.push(truncToInt((double)s.number() * randomDouble())); }},
    {4005, [](ScriptRun& s) { s.push(truncToInt(randomDouble() * (double)(int)(Wrapping(s.number()) + 1))); }},
    {4006, [](ScriptRun& s) {  // on the line through two points
        const int* const n = s.numbers(5);
        const Wrapping from = n[0], to = n[1], fromX = n[2], toX = n[3], x = n[4];
        s.push(divide((to - from) * (x - fromX), toX - fromX) + from);
    }},
    {4007, sum<addPercent>},
    {4008, sum<setBit>},
    {4009, sum<clearBit>},
    {4010, sum<hasBit>},
    {4011, sum<modulo>},
    {4012, sum<toPower>},
    {4013, sum<root>},
    {4014, sum<bitAnd>},
    {4015, sum<bitOr>},
    {4016, sum<smaller>},
    {4017, sum<larger>},
    {4018, [](ScriptRun& s) {
        const int* const n = s.numbers(3);
        s.push((int)divide64((int64_t)n[0] * n[2], n[1]));
    }},
};

// ---- Texts -------------------------------------------------------------------------------------

template <bool (*TEST)(int)> void isLetterSo(ScriptRun& s) { s.pushFlag(TEST(s.number())); }

Text withoutTags(const Text& text) {
    Text rest = "";
    bool isInTag = false;
    for (int i = 0; i < text.length(); i++) {
        const int letter = text.charAt(i);
        if (letter == '<') isInTag = true;
        else if (letter == '>') isInTag = false;
        else if (!isInTag) rest.append(letter);
    }
    return rest;
}

Text dateText(int day) {
    static const char* const MONTHS[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    const LocalDate date = LocalDate::at(gamedays::toMillis(day));
    return Text::number(date.day) + "-" + MONTHS[date.month - 1] + "-" + Text::number(date.year);
}

const ScriptInstruction TEXTS[] = {
    {4100, [](ScriptRun& s) {
        const int number = s.number();
        s.push(s.text() + Text::number(number));
    }},
    {4101, [](ScriptRun& s) {
        const Text* const t = s.texts(2);
        s.push(t[0] + t[1]);
    }},
    {4102, [](ScriptRun& s) {
        const int number = s.number();
        s.push(s.text() + Text::signedNumber(number));
    }},
    {4103, [](ScriptRun& s) { s.push(s.text().toLowerCase()); }},
    {4104, [](ScriptRun& s) { s.push(dateText(s.number())); }},
    {4105, [](ScriptRun& s) {  // for a man, for a woman
        const Text* const t = s.texts(2);
        s.push(theClient().players.self->appearance != nullptr && theClient().players.self->appearance->gender ? t[1] : t[0]);
    }},
    {4106, [](ScriptRun& s) { s.push(Text::number(s.number())); }},
    {4107, [](ScriptRun& s) {
        const Text* const t = s.texts(2);
        s.push(t[0].compareAlphabetically(t[1]));
    }},
    {4108, [](ScriptRun& s) {  // how many lines it takes, in a width and a font
        const int* const n = s.numbers(2);
        s.push(theClient().fontMetrics.get(n[1])->getParagraphLineCount(s.text(), n[0]));
    }},
    {4109, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        s.push(theClient().fontMetrics.get(n[1])->getMaxLineWidth(s.text(), n[0]));
    }},
    {4110, [](ScriptRun& s) {
        const Text* const t = s.texts(2);
        s.push(s.flag() ? t[0] : t[1]);
    }},
    {4111, [](ScriptRun& s) { s.push(Font::escape(s.text())); }},
    {4112, [](ScriptRun& s) {
        const int letter = s.number();
        if (letter == -1) throw Error("null char");
        s.push(s.text().append(letter));
    }},
    {4113, isLetterSo<letters::isPrintable>},
    {4114, isLetterSo<letters::isLetterOrDigit>},
    {4115, isLetterSo<letters::isLetter>},
    {4116, isLetterSo<letters::isDigit>},
    {4117, [](ScriptRun& s) {
        const Text text = s.text();
        s.push(text == nullptr ? 0 : text.length());
    }},
    {4118, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        s.push(s.text().substring(n[0], n[1]));
    }},
    {4119, [](ScriptRun& s) { s.push(withoutTags(s.text())); }},
    {4120, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        s.push(s.text().indexOf(n[0], n[1]));
    }},
    {4121, [](ScriptRun& s) {
        const Text* const t = s.texts(2);
        s.push(t[0].indexOf(t[1], s.number()));
    }},
    {4122, [](ScriptRun& s) { s.push(letters::toLowerCase(s.number())); }},
    {4123, [](ScriptRun& s) { s.push(letters::toUpperCase(s.number())); }},
    {4124, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        s.push(formatNumber(theClient().language, n[1] != 0, 0, n[0]));
    }},
};

// ---- What the cache knows ----------------------------------------------------------------------

const int TEXT_TYPE = 's';

// Pushes the value that a thing has under a number.
template <typename List> void pushParam(ScriptRun& s, List& list) {
    const int* const n = s.numbers(2);
    const int id = n[0], key = n[1];
    const Ref<ParamType> type = theClient().paramTypes.get(key);
    if (type->isString()) s.push(list.get(id)->params.getText(key, type->defaultString));
    else s.push(list.get(id)->params.getInt(key, type->defaultInt));
}

// The option of an item with a number from 1 to 5.
template <UniqueArray<Text> ObjType::* OPTIONS> void pushItemOption(ScriptRun& s) {
    const int* const n = s.numbers(2);
    const int option = n[1];
    const Ref<ObjType> type = theClient().objTypes.get(n[0]);
    const UniqueArray<Text>& options = (*type).*OPTIONS;
    s.push(option >= 1 && option <= 5 && options.at(option - 1) != nullptr ? options.at(option - 1) : Text(""));
}

// The same item as a banknote, or as itself.
template <bool AS_NOTE> void pushOtherForm(ScriptRun& s) {
    const int item = s.number();
    const Ref<ObjType> type = theClient().objTypes.get(item);
    const bool isOther = AS_NOTE ? type->certtemplate == -1 : type->certtemplate >= 0;
    s.push(isOther && type->certlink >= 0 ? type->certlink : item);
}

void pushNextFound(ScriptRun& s) { s.push(theClient().find.next()); }
void findFromStart(ScriptRun&) { theClient().find.restart(); }

void lookUp(ScriptRun& s) {  // in a table, whose types have to be those
    const int* const n = s.numbers(4);
    const int keyType = n[0], valueType = n[1], key = n[3];
    const Ref<EnumType> table = theClient().enumTypes.get(n[2]);
    if (table->keyType != keyType || table->valueType != valueType) throw Error("C3408-1");
    if (valueType == TEXT_TYPE) s.push(table->getString(key));
    else s.push(table->getInt(key));
}

const ScriptInstruction CACHE[] = {
    {3400, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        s.push(theClient().enumTypes.get(n[0])->getString(n[1]));
    }},
    {3408, lookUp},
    {3409, [](ScriptRun& s) {
        const int* const n = s.numbers(3);
        const int valueType = n[0], id = n[1], value = n[2];
        if (id == -1) throw Error("C3409-2");
        const Ref<EnumType> table = theClient().enumTypes.get(id);
        if (table->valueType != valueType) throw Error("C3409-1");
        s.pushFlag(table->containsValue(value));
    }},
    {3410, [](ScriptRun& s) {
        const int id = s.number();
        const Text value = s.text();
        if (id == -1) throw Error("C3410-2");
        const Ref<EnumType> table = theClient().enumTypes.get(id);
        if (table->valueType != TEXT_TYPE) throw Error("C3410-1");
        s.pushFlag(table->containsValue(value));
    }},
    {3411, [](ScriptRun& s) { s.push(theClient().enumTypes.get(s.number())->size()); }},
    {4200, [](ScriptRun& s) { s.push(theClient().objTypes.get(s.number())->name); }},
    {4201, pushItemOption<&ObjType::ops>},   // on the ground
    {4202, pushItemOption<&ObjType::iops>},  // carried
    {4203, [](ScriptRun& s) { s.push(theClient().objTypes.get(s.number())->cost); }},
    {4204, [](ScriptRun& s) { s.pushFlag(theClient().objTypes.get(s.number())->stackable == 1); }},
    {4205, pushOtherForm<true>},
    {4206, pushOtherForm<false>},
    {4207, [](ScriptRun& s) { s.pushFlag(theClient().objTypes.get(s.number())->members); }},
    {4208, [](ScriptRun& s) { pushParam(s, theClient().objTypes); }},
    {4210, [](ScriptRun& s) {  // items by name, maybe only those for sale
        const bool isForSale = s.flag();
        s.push(theClient().find.items(s.text(), isForSale));
    }},
    {4211, pushNextFound},
    {4212, findFromStart},
    {4300, [](ScriptRun& s) { pushParam(s, theClient().npcTypes); }},
    {4400, [](ScriptRun& s) { pushParam(s, theClient().locTypes); }},
    {4500, [](ScriptRun& s) { pushParam(s, theClient().structTypes); }},
    {5071, [](ScriptRun& s) {  // phrases of quick chat
        const bool isOfSecondList = s.flag();
        s.push(theClient().find.phrases(s.text(), isOfSecondList));
    }},
    {5072, pushNextFound},
    {5073, findFromStart},
};

// ---- Dates -------------------------------------------------------------------------------------

bool isLeapYear(int year) {
    if (year < 0) return (year + 1) % 4 == 0;
    return year % 4 == 0 && (year < 1582 || year % 100 != 0 || year % 400 == 0);
}

const ScriptInstruction DATES[] = {
    {6300, [](ScriptRun& s) { s.push((int)(MonotonicClock::currentTimeMillis() / 60000)); }},
    {6301, [](ScriptRun& s) { s.push(gamedays::at(MonotonicClock::currentTimeMillis())); }},
    {6302, [](ScriptRun& s) {
        const int* const n = s.numbers(3);  // day, month from 0, year
        s.push(gamedays::of(n[2], n[1] + 1, n[0]));
    }},
    {6303, [](ScriptRun& s) { s.push(LocalDate::at(MonotonicClock::currentTimeMillis()).year); }},
    {6304, [](ScriptRun& s) { s.pushFlag(isLeapYear(s.number())); }},
};

} // namespace

void addValueInstructions(ScriptInstructions& to) {
    to.add(NUMBERS);
    to.add(TEXTS);
    to.add(CACHE);
    to.add(DATES);
}

} // namespace rt4
