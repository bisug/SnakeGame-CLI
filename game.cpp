#include "game.h"
#include "terminal.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <random>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace snake {

Game::Game(int width, int height)
    : width_(width), height_(height),
      rng_(std::random_device{}() ^
           static_cast<uint32_t>(std::chrono::steady_clock::now()
                                     .time_since_epoch()
                                     .count())) {
    if (width_ < 5 || height_ < 5)
        throw std::runtime_error("Board too small");
    reset();
    state_ = State::Ready;
    lastStep_ = std::chrono::steady_clock::now();
}

// Center the snake, reset score and speed, then drop the first food.
void Game::reset() {
    snake_.clear();
    const int cy = height_ / 2;
    const int cx = width_ / 2;
    for (int i = 0; i < kStartLen; ++i)
        snake_.push_back({cx - i, cy});
    dir_ = nextDir_ = Direction::Right;
    score_ = 0;
    stepMs_ = kBaseStepMs;
    spawnFood();
}

// Begin (or resume) play.
void Game::start() {
    state_ = State::Running;
    lastStep_ = std::chrono::steady_clock::now();
}

// Unit offset for a direction.
Point Game::delta(Direction d) {
    switch (d) {
        case Direction::Up:    return {0, -1};
        case Direction::Down:  return {0, 1};
        case Direction::Left:  return {-1, 0};
        case Direction::Right: return {1, 0};
    }
    return {0, 0};
}

// Two directions cancel when their offsets sum to zero.
bool Game::isOpposite(Direction a, Direction b) {
    const Point da = delta(a), db = delta(b);
    return da.x + db.x == 0 && da.y + db.y == 0;
}

// Queue a turn: accept at most one per step, never a direct reversal.
void Game::tryDir(Direction d) {
    if (nextDir_ != dir_) return;        // a turn is already queued
    if (isOpposite(d, dir_)) return;     // never reverse into the body
    nextDir_ = d;
}

// Apply a direction coming from player input.
void Game::applyDir(Direction d) {
    if (state_ == State::Ready) {
        if (isOpposite(d, dir_)) return; // avoid instant reversal on start
        dir_ = nextDir_ = d;
        start();
        dirty_ = true;
        return;
    }
    if (state_ == State::Running)
        tryDir(d);
}

// True if a cell is part of the snake.
bool Game::occupied(const Point& p) const {
    return std::any_of(snake_.begin(), snake_.end(),
                       [&](const Point& s) { return s == p; });
}

// Pick a free interior cell for the food; a full board is a win.
void Game::spawnFood() {
    const int interior = (width_ - 2) * (height_ - 2);
    if (static_cast<int>(snake_.size()) >= interior) {
        state_ = State::Won;
        return;
    }
    std::uniform_int_distribution<int> dx(1, width_ - 2);
    std::uniform_int_distribution<int> dy(1, height_ - 2);
    Point p;
    do {
        p.x = dx(rng_);
        p.y = dy(rng_);
    } while (occupied(p));   // ponytail: O(n^2) worst case; build occupancy from grid if board grows large
    food_ = p;
}

// Advance the simulation by one step.
void Game::step() {
    dir_ = nextDir_;
    const Point head = snake_.front();
    const Point d = delta(dir_);
    const Point next = {head.x + d.x, head.y + d.y};

    // Wall collision.
    if (next.x <= 0 || next.x >= width_ - 1 || next.y <= 0 || next.y >= height_ - 1) {
        state_ = State::GameOver;
        return;
    }

    const bool eating = (next == food_);
    // When not eating, the tail cell vacates this step, so skip it.
    const size_t limit = eating ? snake_.size() : snake_.size() - 1;
    for (size_t i = 0; i < limit; ++i) {
        if (snake_[i] == next) {
            state_ = State::GameOver;
            return;
        }
    }

    snake_.push_front(next);
    if (eating) {
        ++score_;
        spawnFood();
        if (stepMs_ > kMinStepMs && score_ % 5 == 0)
            stepMs_ -= 5; // speed up slightly as the snake grows
    } else {
        snake_.pop_back();
    }
}

// Map a polled key to game intent.
void Game::handleInput() {
    switch (Terminal::poll()) {
        case Key::None:    return;
        case Key::Quit:    quit_ = true; return;
        case Key::Restart: reset(); start(); dirty_ = true; return;
        case Key::Faster:  stepMs_ = std::max(kMinStepMs, stepMs_ - 10); dirty_ = true; return;
        case Key::Slower:  stepMs_ = std::min(kMaxStepMs, stepMs_ + 10); dirty_ = true; return;
        case Key::Pause:
            if (state_ == State::Running) { state_ = State::Paused; dirty_ = true; }
            else if (state_ == State::Paused) { start(); dirty_ = true; }
            return;
        case Key::Up:    applyDir(Direction::Up);    return;
        case Key::Down:  applyDir(Direction::Down);  return;
        case Key::Left:  applyDir(Direction::Left);  return;
        case Key::Right: applyDir(Direction::Right); return;
    }
}

// Main loop: poll input, step on a fixed timer, redraw only when dirty.
void Game::run() {
    using namespace std::chrono;
    while (!quit_) {
        handleInput();
        if (state_ == State::Running) {
            if (steady_clock::now() - lastStep_ >= milliseconds(stepMs_)) {
                lastStep_ = steady_clock::now();
                step();
                dirty_ = true;
            } else {
                std::this_thread::sleep_for(milliseconds(1));
            }
        } else {
            std::this_thread::sleep_for(milliseconds(5));
        }
        if (dirty_) {
            render();
            dirty_ = false;
        }
    }
}

// Center a string within width w.
std::string Game::center(const std::string& s, int w) const {
    if (static_cast<int>(s.size()) >= w)
        return s.substr(0, static_cast<size_t>(w));
    const int pad = (w - static_cast<int>(s.size())) / 2;
    return std::string(pad, ' ') + s +
           std::string(w - pad - static_cast<int>(s.size()), ' ');
}

// Message overlaid on the board for non-running states.
std::string Game::overlayText() const {
    switch (state_) {
        case State::Ready:    return "PRESS A DIRECTION TO START";
        case State::Paused:   return "PAUSED - SPACE TO RESUME";
        case State::GameOver: return "GAME OVER - R RESTART, Q QUIT";
        case State::Won:      return "YOU WIN! - R RESTART, Q QUIT";
        default:              return "";
    }
}

// Title art shown on the Ready screen.
std::vector<std::string> Game::titleText() const {
    return {
        "SNAKE",
        "",
        "Bisu G - https://github.com/bisug",
        "",
        "press a direction to start",
    };
}

// Build the whole frame in one buffer and write it in a single flush.
void Game::render() const {
    std::vector<char> grid(static_cast<size_t>(width_) * height_, ' ');
    auto at = [&](int x, int y) { return y * width_ + x; };

    grid[at(food_.x, food_.y)] = '*';
    for (size_t i = 0; i < snake_.size(); ++i)
        grid[at(snake_[i].x, snake_[i].y)] = (i == 0) ? '@' : 'o';

    std::string status = "Score: " + std::to_string(score_) +
                         "   Speed: " + std::to_string(stepMs_) + "ms   Status: ";
    switch (state_) {
        case State::Ready:    status += "Ready";     break;
        case State::Running:  status += "Running";   break;
        case State::Paused:   status += "Paused";    break;
        case State::GameOver: status += "Game Over"; break;
        case State::Won:      status += "You Win";   break;
    }

    const std::string footer =
        "WASD/Arrows: move   Space: pause   +/-: speed   R: restart   Q: quit";
    const std::string msg = overlayText();
    const int midY = height_ / 2;
    const int innerW = width_ - 2;
    static const std::vector<std::string> art = titleText();
    const int artStart = (height_ - 2 - static_cast<int>(art.size())) / 2;

    std::string out;
    out.reserve(static_cast<size_t>(width_ + 1) * (height_ + 4) + 128);
    out += status;
    out += '\n';

    for (int y = 0; y < height_; ++y) {
        out += '#';
        if (y == 0 || y == height_ - 1) {
            out.append(static_cast<size_t>(innerW), '#');
        } else if (state_ == State::Ready) {
            const int row = (y - 1) - artStart;
            if (row >= 0 && row < static_cast<int>(art.size()))
                out += center(art[row], innerW);
            else
                out += center(std::string(), innerW);
        } else if (state_ != State::Running && y == midY && !msg.empty()) {
            out += center(msg, innerW);
        } else {
            for (int x = 1; x < width_ - 1; ++x)
                out += grid[at(x, y)];
        }
        out += '#';
        out += '\n';
    }

    out += footer;

    Terminal::home();
    Terminal::write(out);
}

} // namespace snake
