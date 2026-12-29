// c++ -std=c++17 tests/party_test.cpp -o /tmp/party_test && /tmp/party_test
#undef NDEBUG
#include <cassert>

#include "../src/party.h"

int main() {
    const PartyState off = parseParty("");
    assert(off.presets.empty() && off.keys.empty() && off.qrSize == 0);

    const PartyState on = parseParty("presets favorites\nkey ok skip\nqr 2 1001\ntoast 3 Now playing: A  B\n");
    assert(on.presets == "favorites" && on.keys.at("ok") == "skip");
    assert(on.qrSize == 2 && on.qr == "1001");
    assert(on.toastSeq == "3" && on.toast == "Now playing: A  B");

    assert(parseParty("qr 3 1001\n").qrSize == 0);
    assert(parseParty("qr 100000 1\n").qrSize == 0);
}
