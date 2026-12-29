// Exercise only menu input. Any IPC call means an incomplete or invalid
// choice was accepted, and an EOF retry loop must fail in bounded time.
#include <cstdlib>
#include <iostream>
#include <sstream>
#include "comm.h"

#define main SenderMenu
#include "../sender/sender.cpp"
#undef main
#define main ReceiverMenu
#include "../Test_v3/receiver.cpp"
#undef main

int StartSocketSender(const char*) { std::abort(); }
int StartSharedMemorySender(const char*) { std::abort(); }
int StartPipeSender(const char*) { std::abort(); }
int StartMailslotSender(const char*) { std::abort(); }
int StartSocketReceiver() { std::abort(); }
int StartSharedMemoryReceiver() { std::abort(); }
int StartPipeReceiver() { std::abort(); }
int StartMailslotReceiver() { std::abort(); }

class LimitedOutput : public std::streambuf {
    int remaining = 4096;

    int_type overflow(int_type ch) override {
        if (--remaining < 0) {
            std::abort();
        }
        return ch;
    }
};

static void CheckMenu(int (*menu)(), const char* input) {
    std::istringstream stream(input);
    LimitedOutput output;
    auto* in = std::cin.rdbuf(stream.rdbuf());
    auto* out = std::cout.rdbuf(&output);
    auto* err = std::cerr.rdbuf(&output);
    if (menu() != 0) {
        std::abort();
    }
    std::cin.rdbuf(in);
    std::cout.rdbuf(out);
    std::cerr.rdbuf(err);
}

int main() {
    for (auto menu : { SenderMenu, ReceiverMenu }) {
        CheckMenu(menu, "");
        CheckMenu(menu, "invalid\n");
        CheckMenu(menu, "9\n5\n");
    }
    CheckMenu(SenderMenu, "2\n");
    std::cout << "PASS: menu EOF, invalid choices and missing message\n";
}
