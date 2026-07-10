#pragma once

#include <string>

#ifdef _WIN32
#  include <windows.h>
#else
#  include <termios.h>
#endif

namespace snake {

// Keys the game understands.
enum class Key {
    None,
    Up, Down, Left, Right,
    Pause,
    Restart,
    Quit,
    Faster,
    Slower,
};

// RAII terminal handle. Switches to raw mode (no echo, non-canonical) for the
// object's lifetime and restores the original mode on destruction.
class Terminal {
public:
    Terminal();
    ~Terminal();

    Terminal(const Terminal&) = delete;
    Terminal& operator=(const Terminal&) = delete;

    static Key poll();        // non-blocking key read; Key::None if none pending
    static void clear();
    static void home();
    static void hideCursor();
    static void showCursor();
    static void write(const std::string& s);

private:
    static Key mapChar(int c);

#ifdef _WIN32
    static HANDLE hIn_, hOut_;
    static DWORD inMode_, outMode_;
#else
    static termios origTerm_;
#endif
};

} // namespace snake
