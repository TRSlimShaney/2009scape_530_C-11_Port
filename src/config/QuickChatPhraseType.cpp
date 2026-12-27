#include "config/QuickChatPhraseType.h"

#include "client/Client.h"
#include <cstdint>
#include <string>

#include "config/EnumType.h"
#include "config/EnumTypeList.h"
#include "config/ObjType.h"
#include "config/ObjTypeList.h"
#include "config/QuickChatPhraseTypeList.h"
#include "core/Buffer.h"
#include "core/Errors.h"

namespace rt4 {

namespace {

// How long a command's value is in a message that is sent (0: the server fills it in) and in one that
// comes, and how many parameters it has
struct Command {
    int bytesSent, bytesRead, params;
};
const Command COMMANDS[] = {
    {2, 2, 1}, {2, 2, 0}, {4, 4, 0}, {0, 2, 0}, {1, 1, 1}, {8, 8, 0}, {0, 4, 2}, {0, 1, 1},
    {0, 4, 1}, {0, 4, 1}, {2, 2, 0}, {0, 1, 2}, {0, 1, 0}, {0, 1, 0}, {0, 4, 1}, {0, 1, 0},
};
const int COMMAND_COUNT = sizeof COMMANDS / sizeof *COMMANDS;

const Command& commandOf(int type) {
    if (type < 0 || type >= COMMAND_COUNT) throw BoundsError(std::to_string(type));
    return COMMANDS[type];
}

Text textOf(Client& client, int command, ArrayView<const int> params, int64_t value) {
    switch (command) {
        case 0: case 6: case 7: case 11: return client.enumTypes.get(params[0])->getString((int)value);
        case 1: case 10: return client.objTypes.get((int)value)->name;
        default: return Text();
    }
}

} // namespace

void QuickChatPhraseType::postDecode() { QuickChatPhraseTypeList::toArchiveOf(id, automaticResponses); }

int QuickChatPhraseType::getDynamicCommand(int index) const {
    return index < 0 || index >= getDynamicCommandCount() ? -1 : dynamicCommandTypes.at(index);
}

int QuickChatPhraseType::getDynamicCommandParam(int paramIndex, int commandIndex) const {
    if (commandIndex < 0 || commandIndex >= getDynamicCommandCount()) return -1;
    const UniqueArray<int>& params = dynamicCommandParams.at(commandIndex);
    return paramIndex < 0 || paramIndex >= params.length() ? -1 : params.at(paramIndex);
}

void QuickChatPhraseType::decodeField(int field, Buffer& buffer) {
    if (field == 1) {
        textSegments = buffer.gjstr().split('<');
    } else if (field == 2) {
        automaticResponses = buffer.g2s(buffer.g1());
    } else if (field == 3) {
        const int count = buffer.g1();
        dynamicCommandTypes = UniqueArray<int>(count);
        dynamicCommandParams = UniqueArray<UniqueArray<int>>(count);
        for (int i = 0; i < count; i++) {
            dynamicCommandTypes.at(i) = buffer.g2();
            dynamicCommandParams.at(i) = buffer.g2s(commandOf(dynamicCommandTypes.at(i)).params);
        }
    } else if (field == 4) {
        searchable = false;
    }
}

Text QuickChatPhraseType::getText() const {
    if (textSegments.empty()) return "";
    Text text = textSegments[0];
    for (int i = 1; i < textSegments.length(); i++) text += "..." + textSegments.at(i);
    return text;
}

void QuickChatPhraseType::encodeMessage(Buffer& to, ArrayView<const int> values) const {
    for (int i = 0; i < getDynamicCommandCount() && i < values.length(); i++) {
        const int bytes = commandOf(dynamicCommandTypes.at(i)).bytesSent;
        if (bytes > 0) to.pVarLong(bytes, values[i]);
    }
}

Text QuickChatPhraseType::decodeMessage(Client& client, Buffer& from) const {
    Text message = "";
    for (int i = 0; i < getDynamicCommandCount(); i++) {
        const int command = dynamicCommandTypes.at(i);
        const int64_t value = from.gVarLong(commandOf(command).bytesRead);
        const Text text = textOf(client, command, dynamicCommandParams.at(i), value);
        message += textSegments.at(i);
        message += text == nullptr ? Text::number(value) : text;
    }
    return message + textSegments.at(textSegments.length() - 1);
}

} // namespace rt4
