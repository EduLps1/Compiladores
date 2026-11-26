#ifndef R2D2_ROBOT_HPP
#define R2D2_ROBOT_HPP

#include <cstdint>
#include <istream>
#include <ostream>
#include <string>

namespace bd1 {
struct GridPosition {
    int row;
    int column;
    bool operator==(const GridPosition&) const = default;
};
enum class Heading { North, East, South, West };
class RobotWorld {
public:
    explicit RobotWorld(std::uint32_t seed, int rows = 10, int columns = 10);
    [[nodiscard]] int rows() const { return rows_; }
    [[nodiscard]] int columns() const { return columns_; }
    [[nodiscard]] GridPosition origin() const { return origin_; }
    [[nodiscard]] GridPosition goal() const { return goal_; }
    [[nodiscard]] GridPosition position() const { return position_; }
    [[nodiscard]] Heading heading() const { return heading_; }
    [[nodiscard]] std::uint64_t distance() const { return distance_; }
    [[nodiscard]] int minimum_distance() const;
    [[nodiscard]] int maximum_distance() const;
    [[nodiscard]] bool at_goal() const { return position_ == goal_; }
    [[nodiscard]] bool front_clear() const;
    void turn_left();
    void turn_right();
    // Rejects a boundary-crossing command without changing state.
    // Stops early when the destination is reached.
    [[nodiscard]] bool move(std::int64_t steps, std::string& message);
    void render(std::ostream& out) const;
private:
    std::uint32_t seed_;
    int rows_;
    int columns_;
    GridPosition origin_{};
    GridPosition goal_{};
    GridPosition position_{};
    Heading heading_ = Heading::South;
    std::uint64_t distance_ = 0;
};
struct RobotCommandResult {
    bool ok;
    bool stopped;
    std::string message;
};
RobotCommandResult execute_robot_command(RobotWorld& world, std::string line);
// Returns 0 on arrival, 2 on manual cancellation / EOF.
int run_robot_terminal(std::istream& input, std::ostream& output,
                       std::uint32_t seed, bool clear_screen = false);
} // namespace bd1
#endif
