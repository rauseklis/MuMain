#include "UI/QuestMarker/QuestMarkerModel.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace UI::QuestMarker
{
namespace
{
constexpr float Pi = 3.14159265f;
constexpr int ProfileSides = 40;
constexpr int CapRings = 10;
constexpr int DotSides = 40;
constexpr int DotRings = 28;
constexpr float DotRadius = 0.34f;
constexpr float DotHeight = -1.14f;
constexpr float Thickness = 0.32f;
// How much wider the strokes are than the line they are drawn along below.
constexpr float QuestionWeight = 1.3f;
constexpr float ExclamationWeight = 1.45f;
constexpr float OutlineWidth = 0.014f;
constexpr float ProfileSquareness = 1.f; // 1 is an oval, less is a rounded rectangle
constexpr float CameraTilt = 0.22f;      // the camera looks slightly down, so the tops of the marks show

struct Vector3
{
    float x = 0.f;
    float y = 0.f;
    float z = 0.f;
};

Vector3 operator+(const Vector3& a, const Vector3& b)
{
    return {a.x + b.x, a.y + b.y, a.z + b.z};
}

Vector3 operator-(const Vector3& a, const Vector3& b)
{
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}

Vector3 operator*(const Vector3& a, float factor)
{
    return {a.x * factor, a.y * factor, a.z * factor};
}

float Dot(const Vector3& a, const Vector3& b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vector3 Cross(const Vector3& a, const Vector3& b)
{
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

Vector3 Normalized(const Vector3& a)
{
    const float length = std::sqrt(Dot(a, a));
    return length > 0.f ? a * (1.f / length) : Vector3{0.f, 0.f, 1.f};
}

struct Mesh
{
    std::vector<Vector3> positions;
    std::vector<Vector3> normals;
    std::vector<std::array<int, 4>> quads;
};

// A point of the line the stroke follows, with half the stroke's width there. In the rounded ends `lean` says how
// far the surface has turned towards the direction `along` of the tip (0: not at all, 1: completely).
struct Spine
{
    float x;
    float y;
    float radius;
    float lean = 0.f;
    float alongX = 0.f;
    float alongY = 0.f;
};

void AddBezier(std::vector<Spine>& spine, const std::array<float, 8>& p, float fromRadius, float toRadius, int steps)
{
    for (int i = spine.empty() ? 0 : 1; i <= steps; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(steps);
        const float u = 1.f - t;
        const std::array<float, 4> weight = {u * u * u, 3.f * u * u * t, 3.f * u * t * t, t * t * t};
        float x = 0.f;
        float y = 0.f;
        for (int k = 0; k < 4; ++k)
        {
            x += weight[k] * p[k * 2];
            y += weight[k] * p[k * 2 + 1];
        }
        spine.push_back({x, y, fromRadius + (toRadius - fromRadius) * t});
    }
}

std::vector<Spine> QuestionSpine()
{
    std::vector<Spine> spine;
    AddBezier(spine, {-0.66f, 0.86f, -0.62f, 1.27f, -0.34f, 1.47f, 0.04f, 1.47f}, 0.25f, 0.27f, 20);
    AddBezier(spine, {0.04f, 1.47f, 0.48f, 1.47f, 0.77f, 1.21f, 0.77f, 0.82f}, 0.27f, 0.28f, 20);
    AddBezier(spine, {0.77f, 0.82f, 0.77f, 0.34f, 0.f, 0.3f, 0.f, -0.18f}, 0.28f, 0.23f, 24);
    AddBezier(spine, {0.f, -0.18f, 0.f, -0.27f, 0.f, -0.35f, 0.f, -0.44f}, 0.23f, 0.22f, 8);
    return spine;
}

std::vector<Spine> ExclamationSpine()
{
    constexpr std::array<std::array<float, 2>, 5> Shaft = {
        {{1.46f, 0.33f}, {1.0f, 0.29f}, {0.45f, 0.23f}, {-0.1f, 0.18f}, {-0.42f, 0.16f}}};
    std::vector<Spine> spine;
    for (std::size_t i = 0; i + 1 < Shaft.size(); ++i)
    {
        for (int step = i == 0 ? 0 : 1; step <= 16; ++step)
        {
            const float t = static_cast<float>(step) / 16.f;
            spine.push_back({0.f, Shaft[i][0] + (Shaft[i + 1][0] - Shaft[i][0]) * t,
                             Shaft[i][1] + (Shaft[i + 1][1] - Shaft[i][1]) * t});
        }
    }
    return spine;
}

// Rings that close an end of the stroke in a half circle.
std::vector<Spine> Cap(const Spine& end, const Spine& before)
{
    const Vector3 along = Normalized({end.x - before.x, end.y - before.y, 0.f});
    std::vector<Spine> cap;
    for (int i = 1; i <= CapRings; ++i)
    {
        const float angle = static_cast<float>(i) / CapRings * Pi / 2.f;
        const float reach = end.radius * 0.8f * std::sin(angle);
        cap.push_back({end.x + along.x * reach, end.y + along.y * reach, std::max(0.004f, end.radius * std::cos(angle)),
                       std::sin(angle), along.x, along.y});
    }
    return cap;
}

void RoundEnds(std::vector<Spine>& spine)
{
    const std::vector<Spine> start = Cap(spine[0], spine[1]);
    const std::vector<Spine> finish = Cap(spine[spine.size() - 1], spine[spine.size() - 2]);
    spine.insert(spine.begin(), start.rbegin(), start.rend());
    spine.insert(spine.end(), finish.begin(), finish.end());
}

void AddStroke(Mesh& mesh, const std::vector<Spine>& spine)
{
    const int first = static_cast<int>(mesh.positions.size());
    const int count = static_cast<int>(spine.size());
    for (int i = 0; i < count; ++i)
    {
        const Spine& before = spine[std::max(i - 1, 0)];
        const Spine& after = spine[std::min(i + 1, count - 1)];
        const Vector3 tangent = Normalized({after.x - before.x, after.y - before.y, 0.f});
        const Vector3 side{-tangent.y, tangent.x, 0.f};
        // In a rounded end the thickness shrinks together with the width, so the tip is a dome and not a ridge.
        const float full = spine[i].radius / std::max(0.02f, std::sqrt(1.f - spine[i].lean * spine[i].lean));
        const float depth =
            Thickness * (0.25f + 0.75f * std::min(1.f, full / 0.24f)) * std::min(1.f, spine[i].radius / full);
        for (int j = 0; j < ProfileSides; ++j)
        {
            const float angle = static_cast<float>(j) / ProfileSides * 2.f * Pi;
            const auto squared = [](float value)
            { return std::copysign(std::pow(std::abs(value), ProfileSquareness), value); };
            const float across = squared(std::cos(angle));
            const float out = squared(std::sin(angle));
            mesh.positions.push_back({spine[i].x + side.x * across * spine[i].radius,
                                      spine[i].y + side.y * across * spine[i].radius, out * depth});
            const Vector3 around =
                Normalized({side.x * across * depth, side.y * across * depth, out * spine[i].radius});
            const float level = std::sqrt(1.f - spine[i].lean * spine[i].lean);
            mesh.normals.push_back(
                Normalized(around * level + Vector3{spine[i].alongX, spine[i].alongY, 0.f} * spine[i].lean));
        }
    }
    for (int i = 0; i + 1 < count; ++i)
    {
        for (int j = 0; j < ProfileSides; ++j)
        {
            const int a = first + i * ProfileSides + j;
            const int b = first + i * ProfileSides + (j + 1) % ProfileSides;
            mesh.quads.push_back({a, b, b + ProfileSides, a + ProfileSides});
        }
    }
}

void AddBall(Mesh& mesh, float centerY, float radius)
{
    const int first = static_cast<int>(mesh.positions.size());
    for (int ring = 0; ring <= DotRings; ++ring)
    {
        const float latitude = static_cast<float>(ring) / DotRings * Pi - Pi / 2.f;
        for (int j = 0; j < DotSides; ++j)
        {
            const float longitude = static_cast<float>(j) / DotSides * 2.f * Pi;
            const Vector3 normal{std::cos(latitude) * std::cos(longitude), std::sin(latitude),
                                 std::cos(latitude) * std::sin(longitude)};
            mesh.positions.push_back(normal * radius + Vector3{0.f, centerY, 0.f});
            mesh.normals.push_back(normal);
        }
    }
    for (int ring = 0; ring < DotRings; ++ring)
    {
        for (int j = 0; j < DotSides; ++j)
        {
            const int a = first + ring * DotSides + j;
            const int b = first + ring * DotSides + (j + 1) % DotSides;
            mesh.quads.push_back({a, b, b + DotSides, a + DotSides});
        }
    }
}

Mesh BuildMesh(Shape shape)
{
    std::vector<Spine> spine = shape == Shape::Question ? QuestionSpine() : ExclamationSpine();
    const float weight = shape == Shape::Question ? QuestionWeight : ExclamationWeight;
    for (Spine& point : spine)
    {
        point.radius *= weight;
    }
    RoundEnds(spine);
    Mesh mesh;
    AddStroke(mesh, spine);
    AddBall(mesh, DotHeight, DotRadius);
    return mesh;
}

const Mesh& MeshOf(Shape shape)
{
    static const Mesh question = BuildMesh(Shape::Question);
    static const Mesh exclamation = BuildMesh(Shape::Exclamation);
    return shape == Shape::Question ? question : exclamation;
}

struct Rgb
{
    float red;
    float green;
    float blue;
};

std::uint32_t Pack(const Rgb& colour, float alpha)
{
    const auto channel = [](float value) { return static_cast<std::uint32_t>(std::clamp(value, 0.f, 255.f)); };
    return (channel(alpha) << 24) | (channel(colour.blue) << 16) | (channel(colour.green) << 8) | channel(colour.red);
}

// The paint colour, in linear light from 0 to 1.
Rgb BaseColour(Shape shape)
{
    return shape == Shape::Question ? Rgb{0.045f, 0.27f, 1.f} : Rgb{0.05f, 0.72f, 0.12f};
}

Rgb operator+(const Rgb& a, const Rgb& b)
{
    return {a.red + b.red, a.green + b.green, a.blue + b.blue};
}

Rgb operator*(const Rgb& a, float factor)
{
    return {a.red * factor, a.green * factor, a.blue * factor};
}

Rgb Blend(const Rgb& a, const Rgb& b, float t)
{
    return a * (1.f - t) + b * t;
}

// A bright panel of the imagined room the glossy surface mirrors: left, top, width and height on a 512 by 256 map
// that wraps around the mark.
struct Panel
{
    float left;
    float top;
    float width;
    float height;
    Rgb colour;
};

// The light of that room in one direction: blue sky, a dark horizon, a warm floor and a few bright panels.
Rgb Surroundings(const Vector3& direction)
{
    const float u = (std::atan2(direction.z, direction.x) / (2.f * Pi) + 0.5f) * 512.f;
    const float v = (0.5f - std::asin(std::clamp(direction.y, -1.f, 1.f)) / Pi) * 256.f;

    const Rgb sky{0.27f, 0.46f, 0.81f};
    const Rgb dusk{0.043f, 0.036f, 0.08f};
    const Rgb ground{0.006f, 0.004f, 0.003f};
    const Rgb floor{0.35f, 0.12f, 0.023f};
    const float down = v / 256.f;
    Rgb light = down < 0.45f   ? Blend(sky, dusk, down / 0.45f)
                : down < 0.55f ? Blend(dusk, ground, (down - 0.45f) / 0.1f)
                               : Blend(ground, floor, (down - 0.55f) / 0.45f);

    static const std::array<Panel, 8> Panels = {{{40, 30, 70, 120, {1.f, 0.92f, 0.67f}},
                                                 {230, 20, 28, 150, {1.f, 1.f, 1.f}},
                                                 {330, 70, 90, 50, {1.f, 0.65f, 0.19f}},
                                                 {450, 40, 40, 110, {0.52f, 0.75f, 1.f}},
                                                 {150, 170, 60, 30, {1.f, 0.32f, 0.045f}},
                                                 {130, 60, 14, 90, {1.f, 1.f, 1.f}},
                                                 {290, 110, 120, 10, {1.f, 1.f, 1.f}},
                                                 {490, 90, 16, 80, {1.f, 0.87f, 0.53f}}}};
    constexpr float Softness = 14.f;
    const auto inside = [](float value, float from, float size)
    {
        const float depth = std::min(value - from, from + size - value);
        return std::clamp(depth / Softness + 0.5f, 0.f, 1.f);
    };
    for (const Panel& panel : Panels)
    {
        light = Blend(light, panel.colour, inside(u, panel.left, panel.width) * inside(v, panel.top, panel.height));
    }
    return light;
}

// The sharp glint of one lamp on the surface.
float Glint(const Vector3& normal, const Vector3& towardsLamp)
{
    constexpr float Sharpness = 0.03f;
    const Vector3 halfway = Normalized(towardsLamp + Vector3{0.f, 0.f, 1.f});
    const float facing = std::max(0.f, Dot(normal, halfway));
    const float spread = facing * facing * (Sharpness * Sharpness - 1.f) + 1.f;
    const float peak = Sharpness * Sharpness / (Pi * spread * spread);
    return peak * std::max(0.f, Dot(normal, towardsLamp)) * 0.25f * Pi;
}

// Film-like compression of bright light, then the screen's brightness curve.
float ToScreen(float linear)
{
    const float x = std::max(0.f, linear);
    const float compressed = x * (2.51f * x + 0.03f) / (x * (2.43f * x + 0.59f) + 0.14f);
    return 255.f * std::pow(std::clamp(compressed, 0.f, 1.f), 1.f / 2.2f);
}

// Polished coloured metal: it mirrors the room in its own colour, glows a little and catches two lamps.
std::uint32_t Lit(const Rgb& base, const Vector3& normal)
{
    static const Vector3 keyLamp = Normalized({-4.f, 6.f, 8.f});
    static const Vector3 rimLamp = Normalized({6.f, 1.f, -5.f});
    const Vector3 mirrored = normal * (2.f * normal.z) - Vector3{0.f, 0.f, 1.f};
    const Rgb lamps = Rgb{1.f, 0.94f, 0.82f} * (1.6f * Glint(normal, keyLamp)) +
                      Rgb{0.42f, 0.66f, 1.f} * (1.2f * Glint(normal, rimLamp));
    // An even light that is stronger from the upper left and above, so the faces turned to the player are not flat.
    const float fill = 0.2f + 0.5f * std::max(0.f, Dot(normal, keyLamp)) + 0.22f * normal.y;
    const Rgb light = Surroundings(mirrored) * 1.1f + lamps + Rgb{fill, fill, fill};
    const float gloss = 0.3f * (lamps.red + lamps.green + lamps.blue);
    return Pack({ToScreen(base.red * light.red + gloss), ToScreen(base.green * light.green + gloss),
                 ToScreen(base.blue * light.blue + gloss)},
                255.f);
}

struct Face
{
    float depth;
    std::array<Point, 4> points;
};

struct View
{
    float cosYaw;
    float sinYaw;
    float cosTilt;
    float sinTilt;

    Vector3 Turn(const Vector3& p) const
    {
        const float x = p.x * cosYaw + p.z * sinYaw;
        const float z = -p.x * sinYaw + p.z * cosYaw;
        return {x, p.y * cosTilt - z * sinTilt, p.y * sinTilt + z * cosTilt};
    }
};

// The renderer may cull quads by their winding, so every quad is handed over counter-clockwise.
void Emit(const std::array<Point, 4>& quad, std::vector<Point>& out)
{
    float area = 0.f;
    for (int i = 0; i < 4; ++i)
    {
        const Point& a = quad[i];
        const Point& b = quad[(i + 1) % 4];
        area += a.x * b.y - b.x * a.y;
    }
    if (area >= 0.f)
    {
        out.insert(out.end(), quad.begin(), quad.end());
    }
    else
    {
        out.insert(out.end(), quad.rbegin(), quad.rend());
    }
}

void AddGlow(const Rgb& base, float centerX, float centerY, float radius, std::vector<Point>& out)
{
    constexpr int Segments = 24;
    const Point center{centerX, centerY, Pack(base, 70.f)};
    const std::uint32_t edge = Pack(base, 0.f);
    for (int i = 0; i < Segments; ++i)
    {
        const float from = static_cast<float>(i) / Segments * 2.f * Pi;
        const float to = static_cast<float>(i + 1) / Segments * 2.f * Pi;
        const Point a{centerX + std::cos(from) * radius * 0.75f, centerY + std::sin(from) * radius, edge};
        const Point b{centerX + std::cos(to) * radius * 0.75f, centerY + std::sin(to) * radius, edge};
        Emit({center, a, b, center}, out);
    }
}
} // namespace

void BuildMarker(Shape shape, float yaw, float centerX, float bottomY, float height, std::vector<Point>& out)
{
    out.clear();
    const Mesh& mesh = MeshOf(shape);

    const auto [low, high] = std::minmax_element(mesh.positions.begin(), mesh.positions.end(),
                                                 [](const Vector3& a, const Vector3& b) { return a.y < b.y; });
    const float bottom = low->y;
    const float scale = height / (high->y - bottom);
    const View view{std::cos(yaw), std::sin(yaw), std::cos(CameraTilt), std::sin(CameraTilt)};
    const auto toScreen = [&](const Vector3& turned, std::uint32_t colour)
    {
        return Point{centerX + turned.x * scale, bottomY + (turned.y - bottom * view.cosTilt) * scale, colour,
                     turned.z * scale};
    };

    const Rgb base = BaseColour(shape);
    const Rgb paint = base * 255.f;
    const Rgb rim = shape == Shape::Question ? Rgb{8.f, 28.f, 78.f} : Rgb{8.f, 58.f, 22.f};
    AddGlow(paint, centerX, bottomY + height * 0.55f, height * 0.85f, out);

    static std::vector<Face> faces;
    faces.clear();
    // Two passes: the surface, and a slightly bigger dark shell of which only the far side is drawn (the outline).
    for (const bool outline : {true, false})
    {
        const float grow = outline ? OutlineWidth : 0.f;
        for (const auto& quad : mesh.quads)
        {
            std::array<Vector3, 4> turned;
            std::array<Vector3, 4> normals;
            Vector3 normal;
            for (int i = 0; i < 4; ++i)
            {
                turned[i] = view.Turn(mesh.positions[quad[i]] + mesh.normals[quad[i]] * grow);
                normals[i] = view.Turn(mesh.normals[quad[i]]);
                normal = normal + normals[i];
            }
            if (outline ? normal.z >= 0.f : normal.z < 0.f)
            {
                continue;
            }

            Face face;
            face.depth = (turned[0].z + turned[1].z + turned[2].z + turned[3].z) / 4.f;
            for (int i = 0; i < 4; ++i)
            {
                face.points[i] = toScreen(turned[i], outline ? Pack(rim, 255.f) : Lit(base, normals[i]));
            }
            faces.push_back(face);
        }
    }

    std::sort(faces.begin(), faces.end(), [](const Face& a, const Face& b) { return a.depth < b.depth; });
    for (const Face& face : faces)
    {
        Emit(face.points, out);
    }
}
} // namespace UI::QuestMarker
