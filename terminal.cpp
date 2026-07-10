#include "terminal.h"

#include <cstdio>
#include <stdexcept>

#ifdef _WIN32
#  include <conio.h>
#else
#  include <poll.h>
#  include <termios.h>
#  include <unistd.h>
#endif

namespace snake {

#ifdef _WIN32
#  pragma comment(lib, "winmm.lib")   // timeBeginPeriod / timeEndPeriod
HANDLE Terminal::hIn_ = INVALID_HANDLE_VALUE;
HANDLE Terminal::hOut_ = INVALID_HANDLE_VALUE;
DWORD Terminal::inMode_ = 0;
DWORD Terminal::outMode_ = 0;
#else
termios Terminal::origTerm_{};
#endif

Terminal::Terminal() {
#ifdef _WIN32
    hOut_ = GetStdHandle(STD_OUTPUT_HANDLE);
    hIn_ = GetStdHandle(STD_INPUT_HANDLE);
    if (hOut_ == INVALID_HANDLE_VALUE || hIn_ == INVALID_HANDLE_VALUE)
        throw std::runtime_error("Failed to acquire console handles");
    if (!GetConsoleMode(hOut_, &outMode_) || !GetConsoleMode(hIn_, &inMode_))
        throw std::runtime_error("Failed to read console mode");
    SetConsoleMode(hOut_, outMode_ | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    SetConsoleMode(hIn_, inMode_ & ~(ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT));
    timeBeginPeriod(1);   // ponytail: raise Win timer resolution so 1ms sleeps are real
#else
    if (tcgetattr(STDIN_FILENO, &origTerm_) != 0)
        throw std::runtime_error("Failed to read terminal attributes");
    termios raw = origTerm_;
    raw.c_lflag &= static_cast<tcflag_t>(~(ECHO | ICANON));
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;
    if (tcsetattr(STDIN_FILENO, TCSANOW, &raw) != 0)
        throw std::runtime_error("Failed to configure raw terminal mode");
#endif
    hideCursor();
    clear();
}

Terminal::~Terminal() {
#ifdef _WIN32
    SetConsoleMode(hOut_, outMode_);
    SetConsoleMode(hIn_, inMode_);
    timeEndPeriod(1);
#else
    tcsetattr(STDIN_FILENO, TCSANOW, &origTerm_);
#endif
    showCursor();
    clear();
}

// Read one key without blocking.
Key Terminal::poll() {
#ifdef _WIN32
    if (!_kbhit())
        return Key::None;
    const int c = _getch();
    if (c == 0 || c == 0xE0) {   // arrow keys arrive as a two-byte sequence
        switch (_getch()) {
            case 72: return Key::Up;
            case 80: return Key::Down;
            case 75: return Key::Left;
            case 77: return Key::Right;
            default: return Key::None;
        }
    }
    return mapChar(c);
#else
    unsigned char c;
    if (::read(STDIN_FILENO, &c, 1) <= 0)
        return Key::None;
    if (c == 27) {  // ESC; arrows arrive as ESC [ A/B/C/D
        pollfd pfd{STDIN_FILENO, POLLIN, 0};
        unsigned char seq[2] = {0, 0};
        if (::poll(&pfd, 1, 0) > 0)
            ::read(STDIN_FILENO, seq, 1);
        if (seq[0] == '[' && ::poll(&pfd, 1, 0) > 0)
            ::read(STDIN_FILENO, seq + 1, 1);
        switch (seq[1]) {
            case 'A': return Key::Up;
            case 'B': return Key::Down;
            case 'C': return Key::Right;
            case 'D': return Key::Left;
            default: return Key::None;
        }
    }
    return mapChar(c);
#endif
}

// Map a character key to a game key.
Key Terminal::mapChar(int c) {
    switch (c) {
        case 'w': case 'W': case 'k': case 'K': return Key::Up;
        case 's': case 'S': case 'j': case 'J': return Key::Down;
        case 'a': case 'A': case 'h': case 'H': return Key::Left;
        case 'd': case 'D': case 'l': case 'L': return Key::Right;
        case ' ': case 'p': case 'P':           return Key::Pause;
        case 'r': case 'R':                     return Key::Restart;
        case 'q': case 'Q':                     return Key::Quit;
        case '+': case '=':                     return Key::Faster;
        case '-': case '_':                     return Key::Slower;
        default:                                return Key::None;
    }
}

void Terminal::clear()      { write("\x1b[2J\x1b[H"); }
void Terminal::home()       { write("\x1b[H"); }
void Terminal::hideCursor() { write("\x1b[?25l"); }
void Terminal::showCursor() { write("\x1b[?25h"); }

// Write a string to stdout and flush.
void Terminal::write(const std::string& s) {
    std::fputs(s.c_str(), stdout);
    std::fflush(stdout);
}

} // namespace snake
