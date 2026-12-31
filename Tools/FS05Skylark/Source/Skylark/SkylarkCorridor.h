#pragma once
#include "SkylarkFlight.h"
#include <span>
#include <vector>

namespace fs05::skylark {

// Scenic vehicles have no collision. Reserve their entire swept paths,
// including times when the player hovers or the formation is culled. Also
// retain boxes for fixed details that do not participate in scene queries.
// Coordinates are world centimetres, including the vertical axis.
class Corridor {
public:
    bool route(std::span<const Point> points, double radius, bool loop=true);
    bool detail(Box bounds);
    bool seal();
    bool clear(Point start, Point finish, double radius) const;
    std::size_t size() const { return pieces.size(); }

private:
    struct Piece {
        Point first{}, last{};
        Box bounds{};
        double radius=0; // Zero identifies a fixed box.
    };
    struct Node {
        Box bounds{};
        std::size_t begin=0, end=0, left=0, right=0;
    };
    std::vector<Piece> pieces;
    std::vector<Node> tree;
    bool invalid=false;
    std::size_t group(std::size_t begin, std::size_t end);
    bool test(std::size_t node, Point start, Point finish, double radius) const;
};

} // namespace fs05::skylark
