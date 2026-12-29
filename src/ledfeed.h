// Sends small copies of the picture to HyperHDR on the same TV, which drives the LEDs.
// LG's screen capture does not see this app, so the frames go straight to HyperHDR.
#pragma once

#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <string>

inline std::string base64(const unsigned char* data, size_t size) {
    static const char table[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    out.reserve((size + 2) / 3 * 4);
    for (size_t i = 0; i < size; i += 3) {
        const unsigned n = data[i] << 16 | (i + 1 < size ? data[i + 1] << 8 : 0) | (i + 2 < size ? data[i + 2] : 0);
        out += table[n >> 18];
        out += table[n >> 12 & 63];
        out += i + 1 < size ? table[n >> 6 & 63] : '=';
        out += i + 2 < size ? table[n & 63] : '=';
    }
    return out;
}

// One line of HyperHDR's JSON API. A priority below the screen grabber's 150 wins over it,
// and the short duration hands the LEDs back when frames stop.
inline std::string imageCommand(const unsigned char* rgb, int width, int height) {
    return "{\"command\":\"image\",\"priority\":140,\"origin\":\"projectm\",\"duration\":1000,\"format\":\"rgb\","
           "\"imagewidth\":" + std::to_string(width) + ",\"imageheight\":" + std::to_string(height) +
           ",\"imagedata\":\"" + base64(rgb, static_cast<size_t>(width) * height * 3) + "\"}\n";
}

// A TCP connection that never blocks the render loop: a frame is dropped while the last
// one is still being sent.
class LedFeed {
public:
    ~LedFeed() { drop(); }

    // Connects (or retries every 5 s) and pushes what is pending. True when a frame can be taken.
    bool ready(unsigned now) {
        if (fd_ < 0) {
            if (tried_ != 0 && now - tried_ < 5000) {
                return false;
            }
            tried_ = now ? now : 1;
            connectLocal();
            return false;
        }
        flush();
        char reply[512];
        while (fd_ >= 0 && recv(fd_, reply, sizeof(reply), 0) > 0) {  // replies are not needed
        }
        return fd_ >= 0 && pending_.empty();
    }

    void send(std::string line) {
        pending_ = std::move(line);
        flush();
    }

private:
    void connectLocal() {
        fd_ = socket(AF_INET, SOCK_STREAM, 0);
        if (fd_ < 0) {
            return;
        }
        fcntl(fd_, F_SETFL, O_NONBLOCK);
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(19444);
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        if (connect(fd_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0 && errno != EINPROGRESS) {
            drop();
        }
    }

    void flush() {
        while (fd_ >= 0 && !pending_.empty()) {
            const ssize_t n = ::send(fd_, pending_.data(), pending_.size(), MSG_NOSIGNAL);
            if (n > 0) {
                pending_.erase(0, static_cast<size_t>(n));
            } else {
                if (errno != EAGAIN && errno != EWOULDBLOCK && errno != ENOTCONN) {
                    drop();
                }
                return;
            }
        }
    }

    void drop() {
        if (fd_ >= 0) {
            close(fd_);
        }
        fd_ = -1;
        pending_.clear();
    }

    int fd_ = -1;
    unsigned tried_ = 0;
    std::string pending_;
};
