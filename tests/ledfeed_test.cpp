// c++ -std=c++17 tests/ledfeed_test.cpp -o /tmp/ledfeed_test && /tmp/ledfeed_test
#undef NDEBUG
#include <cassert>

#include "../src/ledfeed.h"

int main() {
    const unsigned char red[] = {255, 0, 0, 255, 0, 0};
    assert(base64(red, 6) == "/wAA/wAA");
    assert(base64(red, 1) == "/w==" && base64(red, 2) == "/wA=");
    const std::string line = imageCommand(red, 2, 1);
    assert(line.back() == '\n' && line.find("\"imagewidth\":2,\"imageheight\":1,\"imagedata\":\"/wAA/wAA\"}") != std::string::npos);
}
