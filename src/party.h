// Party mode, as told by the Sendspin service: a small file with one `name value` per line.
#pragma once

#include <map>
#include <sstream>
#include <string>

struct PartyState {
    std::string presets;                     // "all" or "favorites"; empty when party mode is off
    std::map<std::string, std::string> keys;  // remote key -> action
    int qrSize = 0;
    std::string qr;  // qrSize * qrSize of '0' and '1', row by row
    std::string toastSeq, toast;
};

inline PartyState parseParty(const std::string& text) {
    PartyState state;
    std::istringstream lines(text);
    for (std::string line; std::getline(lines, line);) {
        std::istringstream in(line);
        std::string name;
        in >> name;
        if (name == "presets") {
            in >> state.presets;
        } else if (name == "key") {
            std::string key, action;
            in >> key >> action;
            state.keys[key] = action;
        } else if (name == "qr") {
            int size = 0;
            std::string bits;
            in >> size >> bits;
            // A QR code is at most 177 modules wide.
            if (size > 0 && size <= 177 && bits.size() == static_cast<size_t>(size) * size) {
                state.qrSize = size;
                state.qr = bits;
            }
        } else if (name == "toast") {
            in >> state.toastSeq;
            std::getline(in >> std::ws, state.toast);
        }
    }
    return state;
}
