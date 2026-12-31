#include "doctest.h"

#include "UI/QuestMarker/QuestMarkerModel.h"

#include <algorithm>
#include <vector>

using UI::QuestMarker::BuildMarker;
using UI::QuestMarker::Point;
using UI::QuestMarker::Shape;

namespace
{
struct Box
{
    float left = 1e9f;
    float right = -1e9f;
    float bottom = 1e9f;
    float top = -1e9f;
};

// The solid surface only: the soft glow around the mark is see-through.
Box SolidBounds(const std::vector<Point>& points)
{
    Box box;
    for (const Point& point : points)
    {
        if ((point.color >> 24) != 0xFF)
        {
            continue;
        }
        box.left = std::min(box.left, point.x);
        box.right = std::max(box.right, point.x);
        box.bottom = std::min(box.bottom, point.y);
        box.top = std::max(box.top, point.y);
    }
    return box;
}

struct Channels
{
    double red = 0;
    double green = 0;
    double blue = 0;
};

Channels SolidColour(const std::vector<Point>& points)
{
    Channels sum;
    for (const Point& point : points)
    {
        if ((point.color >> 24) != 0xFF)
        {
            continue;
        }
        sum.red += point.color & 0xFF;
        sum.green += (point.color >> 8) & 0xFF;
        sum.blue += (point.color >> 16) & 0xFF;
    }
    return sum;
}
} // namespace

TEST_CASE("a mark stands on its anchor and has the asked height, however it is turned")
{
    std::vector<Point> points;
    for (const Shape shape : {Shape::Question, Shape::Exclamation})
    {
        for (const float yaw : {0.f, 0.8f, 1.6f, 3.1f, 4.7f})
        {
            BuildMarker(shape, yaw, 500.f, 200.f, 60.f, points);

            REQUIRE_FALSE(points.empty());
            CHECK(points.size() % 4 == 0);
            const Box box = SolidBounds(points);
            CHECK(box.bottom == doctest::Approx(200.f).epsilon(0.02));
            CHECK(box.top - box.bottom == doctest::Approx(60.f).epsilon(0.08));
            CHECK((box.left + box.right) / 2.f == doctest::Approx(500.f).epsilon(0.02));
        }
    }
}

TEST_CASE("the question mark is blue and the exclamation mark is green")
{
    std::vector<Point> points;

    BuildMarker(Shape::Question, 0.f, 0.f, 0.f, 60.f, points);
    Channels colour = SolidColour(points);
    CHECK(colour.blue > colour.green);
    CHECK(colour.blue > colour.red * 1.5);

    BuildMarker(Shape::Exclamation, 0.f, 0.f, 0.f, 60.f, points);
    colour = SolidColour(points);
    CHECK(colour.green > colour.blue * 1.5);
    CHECK(colour.green > colour.red * 1.5);
}

TEST_CASE("every quad turns the same way, so none is culled")
{
    std::vector<Point> points;
    BuildMarker(Shape::Question, 1.2f, 0.f, 0.f, 60.f, points);

    for (std::size_t i = 0; i + 3 < points.size(); i += 4)
    {
        float area = 0.f;
        for (std::size_t corner = 0; corner < 4; ++corner)
        {
            const Point& a = points[i + corner];
            const Point& b = points[i + (corner + 1) % 4];
            area += a.x * b.y - b.x * a.y;
        }
        CHECK(area >= -0.01f);
    }
}
