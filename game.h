#pragma once

#include <chrono>
#include <cstdint>
#include <deque>
#include <random>
#include <string>
#include <vector>

namespace snake {

// A cell on the board.
struct Point { int x, y; };
inline bool operator==(const Point& a, const Point& b) { return a.x == b.x && a.y == b.y; }

// Movement direction.
enum class Direction { Up, Down, Left, Right };

// Game phase.
enum class State { Ready, Running, Paused, GameOver, Won };

class Game {
public:
    explicit Game(int width = kWidth, int height = kHeight);
    void run();

private:
    // Default board size and speed tuning (in milliseconds per step).
    static constexpr int kWidth = 40;
    static constexpr int kHeight = 20;
    static constexpr int kStartLen = 3;
    static constexpr int kBaseStepMs = 110;   // step interval at start
    static constexpr int kMinStepMs = 30;     // fastest step interval
    static constexpr int kMaxStepMs = 400;    // slowest step interval

    void reset();
    void start();
    void handleInput();
    void step();
    void spawnFood();
    bool occupied(const Point& p) const;
    void render() const;
    void tryDir(Direction d);
    void applyDir(Direction d);
    static bool isOpposite(Direction a, Direction b);
    static Point delta(Direction d);
    std::string center(const std::string& s, int w) const;
    std::string overlayText() const;
    std::vector<std::string> titleText() const;

    int width_, height_;
    std::deque<Point> snake_;      // head is at the front
    Point food_{};
    Direction dir_ = Direction::Right;       // committed direction
    Direction nextDir_ = Direction::Right;   // direction queued for next step
    State state_ = State::Ready;
    int score_ = 0;
    int stepMs_ = kBaseStepMs;     // current step interval
    bool quit_ = false;
    bool dirty_ = true;            // redraw needed
    std::mt19937 rng_;
    std::chrono::steady_clock::time_point lastStep_;
};

} // namespace snake
