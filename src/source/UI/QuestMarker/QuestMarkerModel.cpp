#include "UI/QuestMarker/QuestMarkerModel.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace UI::QuestMarker
{
namespace
{
constexpr float Pi = 3.14159265f;
constexpr int ProfileSides = 16;
constexpr int CapRings = 5;
constexpr int DotSides = 16;
constexpr int DotRings = 10;
constexpr float DotRadius = 0.27f;
constexpr float DotHeight = -1.02f;
constexpr float Thickness = 0.23f;
constexpr float OutlineWidth = 0.055f;
constexpr float CameraTilt = 0.22f; // the camera looks slightly down, so the tops of the marks show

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

// A point of the line the stroke follows, with half the stroke's width there.
struct Spine
{
    float x;
    float y;
    float radius;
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
    AddBezier(spine, {-0.66f, 0.86f, -0.62f, 1.27f, -0.34f, 1.47f, 0.04f, 1.47f}, 0.25f, 0.27f, 9);
    AddBezier(spine, {0.04f, 1.47f, 0.48f, 1.47f, 0.77f, 1.21f, 0.77f, 0.82f}, 0.27f, 0.28f, 9);
    AddBezier(spine, {0.77f, 0.82f, 0.77f, 0.34f, 0.f, 0.3f, 0.f, -0.18f}, 0.28f, 0.23f, 11);
    AddBezier(spine, {0.f, -0.18f, 0.f, -0.27f, 0.f, -0.35f, 0.f, -0.44f}, 0.23f, 0.22f, 3);
    return spine;
}

std::vector<Spine> ExclamationSpine()
{
    constexpr std::array<std::array<float, 2>, 5> Shaft = {
        {{1.46f, 0.33f}, {1.0f, 0.29f}, {0.45f, 0.23f}, {-0.1f, 0.18f}, {-0.42f, 0.16f}}};
    std::vector<Spine> spine;
    for (std::size_t i = 0; i + 1 < Shaft.size(); ++i)
    {
        for (int step = i == 0 ? 0 : 1; step <= 4; ++step)
        {
            const float t = static_cast<float>(step) / 4.f;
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
        cap.push_back(
            {end.x + along.x * reach, end.y + along.y * reach, std::max(0.004f, end.radius * std::cos(angle))});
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
        const float depth = Thickness * (0.25f + 0.75f * std::min(1.f, spine[i].radius / 0.24f));
        for (int j = 0; j < ProfileSides; ++j)
        {
            const float angle = static_cast<float>(j) / ProfileSides * 2.f * Pi;
            const float across = std::cos(angle);
            const float out = std::sin(angle);
            mesh.positions.push_back({spine[i].x + side.x * across * spine[i].radius,
                                      spine[i].y + side.y * across * spine[i].radius, out * depth});
            mesh.normals.push_back(
                Normalized({side.x * across * depth, side.y * across * depth, out * spine[i].radius}));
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

Rgb BaseColour(Shape shape)
{
    return shape == Shape::Question ? Rgb{30.f, 120.f, 255.f} : Rgb{32.f, 190.f, 70.f};
}

// Glossy paint under a light from the upper left, with a brighter sky above.
std::uint32_t Lit(const Rgb& base, const Vector3& normal)
{
    static const Vector3 light = Normalized({-0.45f, 0.6f, 0.66f});
    static const Vector3 halfway = Normalized(light + Vector3{0.f, 0.f, 1.f});
    const float diffuse = std::max(0.f, Dot(normal, light));
    const float shine = std::pow(std::max(0.f, Dot(normal, halfway)), 24.f);
    // A second, level highlight draws a bright stripe down the upright strokes.
    static const Vector3 stripe = Normalized({-0.42f, 0.f, 0.9f});
    const float gleam = std::pow(std::max(0.f, Dot(normal, stripe)), 30.f);
    const float sky = std::max(0.f, normal.y) * 0.22f;
    const float shade = 0.36f + 0.72f * diffuse;
    const auto channel = [&](float value)
    { return value * shade + (255.f - value) * sky + 190.f * shine + 110.f * gleam; };
    return Pack({channel(base.red), channel(base.green), channel(base.blue)}, 255.f);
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
    { return Point{centerX + turned.x * scale, bottomY + (turned.y - bottom * view.cosTilt) * scale, colour}; };

    const Rgb base = BaseColour(shape);
    const Rgb rim{base.red * 0.16f, base.green * 0.16f, base.blue * 0.2f};
    AddGlow(base, centerX, bottomY + height * 0.55f, height * 0.85f, out);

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
