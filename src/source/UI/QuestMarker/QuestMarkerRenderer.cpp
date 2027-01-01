#include "stdafx.h"
#include "UI/QuestMarker/QuestMarkerRenderer.h"

#include "Camera/CameraState.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzObject.h"
#include "GameLogic/Quests/QuestMng.h"
#include "Render/Models/ZzzBMD.h"
#include "Render/Renderer/MuRenderer.h"
#include "Render/Renderer/RenderUtils.h"
#include "Render/Textures/ZzzOpenglUtil.h"
#include "UI/QuestMarker/QuestMarkerModel.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
// All lengths are in world units. An npc is about 190 units tall.
constexpr float MarkerHeight = 34.5f;
constexpr float HeadGap = 28.f; // between the top of the head and the mark
constexpr float BobHeight = 3.f;
constexpr double SpinSpeed = 0.0018; // radians per millisecond, a full turn in three and a half seconds
// Vertices further than this from the head joint, looking from above, are not the head: staffs, banners, shoulders.
constexpr float HeadRadius = 25.f;
// The light the mark casts on the npc: a disc around the head, pulled towards the camera so the body doesn't cut it.
constexpr float GlowRadius = 60.f;
constexpr float GlowPull = 45.f;
constexpr int GlowSegments = 32;

// Where an npc's head is, relative to the point it stands on.
struct Head
{
    vec3_t joint;
    float top;
};

// The highest point of the meshes around the head joint. All meshes are posed by the npc's skeleton.
float HeadTopOfMeshes(const BMD& meshes, const OBJECT& npc, int boneCount, const vec3_t joint, float top)
{
    for (int m = 0; m < meshes.NumMeshs; ++m)
    {
        const Mesh_t& mesh = meshes.Meshs[m];
        for (int v = 0; v < mesh.NumVertices; ++v)
        {
            const Vertex_t& vertex = mesh.Vertices[v];
            if (vertex.Node < 0 || vertex.Node >= boneCount)
                continue;

            vec3_t position;
            VectorTransform(vertex.Position, npc.BoneTransform[vertex.Node], position);
            const float x = position[0] - joint[0];
            const float y = position[1] - joint[1];
            if (x * x + y * y < HeadRadius * HeadRadius)
                top = (std::max)(top, position[2]);
        }
    }
    return top;
}

// False, if the model has no head.
bool FindHead(const CHARACTER& c, const OBJECT& o, Head& result)
{
    const BMD& skeleton = Models[o.Type];
    if (o.BoneTransform == nullptr)
        return false;

    int head = -1;
    for (int i = 0; i < skeleton.NumBones && head < 0; ++i)
    {
        if (!skeleton.Bones[i].Dummy && strstr(skeleton.Bones[i].Name, "Head") != nullptr)
            head = i;
    }
    if (head < 0)
        return false;

    const vec3_t joint = {o.BoneTransform[head][0][3], o.BoneTransform[head][1][3], o.BoneTransform[head][2][3]};
    float top = HeadTopOfMeshes(skeleton, o, skeleton.NumBones, joint, joint[2]);
    // Npcs built like players wear their head and helmet as separate models.
    if (o.Type == MODEL_PLAYER)
    {
        for (const int part : {BODYPART_HEAD, BODYPART_HELM})
        {
            if (c.BodyPart[part].Type > 0)
                top = HeadTopOfMeshes(Models[c.BodyPart[part].Type], o, skeleton.NumBones, joint, top);
        }
    }

    Vector(joint[0] * o.Scale, joint[1] * o.Scale, joint[2] * o.Scale, result.joint);
    result.top = top * o.Scale;
    return true;
}

// The head moves with the npc's animation. The mark and its light follow it slowly, so that they don't wobble.
const Head& SmoothedHead(int index, const CHARACTER& c, const OBJECT& o)
{
    static Head smoothed[MAX_CHARACTERS_CLIENT] = {};
    static int owner[MAX_CHARACTERS_CLIENT] = {};

    Head current;
    if (!FindHead(c, o, current))
    {
        Vector(0.f, 0.f, o.BoundingBoxMax[2] - HeadRadius, current.joint);
        current.top = o.BoundingBoxMax[2];
    }

    const bool isNew = owner[index] != c.MonsterIndex;
    owner[index] = c.MonsterIndex;
    const float follow = isNew ? 1.f : (std::min)(0.03f * FPS_ANIMATION_FACTOR, 1.f);
    Head& head = smoothed[index];
    for (int axis = 0; axis < 3; ++axis)
    {
        head.joint[axis] += (current.joint[axis] - head.joint[axis]) * follow;
    }
    head.top += (current.top - head.top) * follow;
    return head;
}

mu::Vertex3D ViewVertex(float x, float y, float z, std::uint32_t color)
{
    return {x, y, z, 0.f, 0.f, 0.f, 0.f, 0.f, color};
}

// The marks have plain vertex colours. While texturing is on, the renderer samples the last bound texture for a
// draw without one of its own, which painted the marks black. The depth mask is switched off after it, because
// DisableTexture switches it on.
void UsePlainColours(bool alphaTest)
{
    DisableTexture(alphaTest);
    DisableDepthMask();
}

// Screen blending: the centre brightens what is behind it in the mark's colour and fades to nothing at the edge.
void DrawGlow(UI::QuestMarker::Shape shape, const vec3_t centre)
{
    vec3_t view;
    VectorTransform(centre, g_Camera.Matrix, view);
    if (view[2] + GlowPull >= -1.f)
        return;

    // Moving towards the camera along the line of sight keeps the disc at the same spot of the screen.
    const float closer = (view[2] + GlowPull) / view[2];
    const float x = view[0] * closer;
    const float y = view[1] * closer;
    const float z = view[2] + GlowPull;
    const float radius = GlowRadius * closer;

    const std::uint32_t middle = shape == UI::QuestMarker::Shape::Question ? mu::PackABGR(0.07f, 0.22f, 0.47f, 1.f)
                                                                           : mu::PackABGR(0.07f, 0.34f, 0.14f, 1.f);
    const std::uint32_t edge = mu::PackABGR(0.f, 0.f, 0.f, 1.f);

    static std::vector<mu::Vertex3D> vertices;
    vertices.clear();
    for (int i = 0; i < GlowSegments; ++i)
    {
        const float from = static_cast<float>(i) / GlowSegments * 2.f * Q_PI;
        const float to = static_cast<float>(i + 1) / GlowSegments * 2.f * Q_PI;
        vertices.push_back(ViewVertex(x, y, z, middle));
        vertices.push_back(ViewVertex(x + std::cos(from) * radius, y + std::sin(from) * radius, z, edge));
        vertices.push_back(ViewVertex(x + std::cos(to) * radius, y + std::sin(to) * radius, z, edge));
        vertices.push_back(ViewVertex(x, y, z, middle));
    }

    EnableAlphaBlend2();
    UsePlainColours(false);
    mu::GetRenderer().RenderQuad3D(vertices, 0u);
}

void DrawMark(UI::QuestMarker::Shape shape, float yaw, const vec3_t bottom)
{
    vec3_t view;
    VectorTransform(bottom, g_Camera.Matrix, view);
    if (view[2] >= -1.f)
        return;

    static std::vector<UI::QuestMarker::Point> points;
    UI::QuestMarker::BuildMarker(shape, yaw, view[0], view[1], MarkerHeight, points);

    static std::vector<mu::Vertex3D> vertices;
    vertices.clear();
    for (const auto& point : points)
    {
        vertices.push_back(ViewVertex(point.x, point.y, view[2] + point.depth, point.color));
    }

    // The quads come ordered from far to near, so they are tested against the scene but don't write depth.
    EnableAlphaTest(false);
    UsePlainColours(true);
    // The renderer takes a limited number of quads in one call.
    constexpr std::size_t BatchVertices = 4096 * 4;
    for (std::size_t first = 0; first < vertices.size(); first += BatchVertices)
    {
        const std::size_t count = (std::min)(BatchVertices, vertices.size() - first);
        mu::GetRenderer().RenderQuad3D({vertices.data() + first, count}, 0u);
    }
}
} // namespace

void UI::QuestMarker::RenderWorldMarkers()
{
    bool drawn = false;
    for (int i = 0; i < MAX_CHARACTERS_CLIENT; i++)
    {
        const CHARACTER& c = CharactersClient[i];
        const OBJECT& o = c.Object;

        if (!o.Live || !o.Visible || o.Alpha <= 0.f || c.Dead > 0 || o.Kind != KIND_NPC)
            continue;

        const BYTE marker = g_QuestMng.GetNpcMarker(static_cast<WORD>(c.MonsterIndex));
        if (marker == 0)
            continue;

        // Marker 1 is a quest to take (question mark), marker 2 one to hand in (exclamation mark).
        const Shape shape = marker == 2 ? Shape::Exclamation : Shape::Question;
        const Head& head = SmoothedHead(i, c, o);

        EnableDepthTest();
        drawn = true;

        const vec3_t light = {o.Position[0] + head.joint[0], o.Position[1] + head.joint[1],
                              o.Position[2] + (head.joint[2] + head.top) * 0.5f};
        DrawGlow(shape, light);

        const float bob = static_cast<float>(sin(WorldTime * 0.004)) * BobHeight;
        const vec3_t bottom = {o.Position[0] + head.joint[0], o.Position[1] + head.joint[1],
                               o.Position[2] + head.top + HeadGap + bob};
        // Neighbouring npcs don't turn in step.
        const float yaw = static_cast<float>(fmod(WorldTime * SpinSpeed + i * 0.7, 2.0 * Q_PI));
        DrawMark(shape, yaw, bottom);
    }

    if (drawn)
    {
        DisableAlphaBlend();
    }
}
