// NewUINameWindow.cpp: implementation of the CNewUINameWindow class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "UI/Chat/Chat.h"
#include "UI/NewUI/Character/NewUINameWindow.h"
#include "Render/Models/ZzzBMD.h"
#include "Engine/Object/ZzzObject.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Engine/Object/ZzzInterface.h"
#include "Engine/Object/ZzzInventory.h"
#include "UI/Legacy/UIControls.h"
#include "GameLogic/Events/CSChaosCastle.h"
#include "GameLogic/Items/PersonalShopTitleImp.h"
#include "GameLogic/Events/MatchEvent.h"
#include "World/MapInfra/MapManager.h"
#include "Camera/CameraProjection.h"
#include "Camera/CameraState.h"
#include "UI/Combat/MonsterHealthBar.h"
#include "GameLogic/Quests/QuestMng.h"
#include "Render/Textures/ZzzTexture.h"
#include "Render/Textures/ZzzOpenglUtil.h"
#include "Render/Renderer/MuRenderer.h"
#include "UI/QuestMarker/QuestMarkerModel.h"

#include <vector>

// DevEditor forward declarations (must be at global scope)
#ifdef _EDITOR
extern "C" bool DevEditor_ShouldRenderItemLabels();
#endif

using namespace SEASON3B;

namespace
{

// Draws a segmented monster HP bar, horizontally centered on centerX with its
// top edge at topY. `steps` is the segment count (HP granularity); `scale`
// horizontally compresses the bar (1.0 == original width).
void DrawHealthBar(int centerX, int topY, float health, int steps, float scale)
{
    const float borderHeight = 2.f;                  // vertical inset (unscaled)
    const float borderWidth = 2.f * scale;           // horizontal inset
    const float stepSeparatorWidth = 1.f * scale;    // gap between segments
    const float segmentSpan = 80.f * scale;          // total span of the segment track
    const float widthPerStep = segmentSpan / steps;  // derived: fewer steps -> wider segments
    const float stepsWidth = segmentSpan - 2.f * stepSeparatorWidth;
    const float totalWidth = stepsWidth + borderWidth * 2.f;

    const int x = centerX - (int)(totalWidth / 2);
    const int y = topY;

    // Drop shadow.
    EnableAlphaTest();
    RenderColorQuadARGB((float)(x + 1), (float)(y + 1), totalWidth, 5.f, 0x80000000u);

    // Dark backing.
    EnableAlphaBlend();
    RenderColorQuadARGB((float)x, (float)y, totalWidth, 5.f, 0xFF330000u);

    // Inner track.
    RenderColorQuadARGB((float)(x + borderWidth), (float)(y + borderHeight), stepsWidth, 1.f,
        0xFF320A00u);

    // HealthStatus < 0 is the "HP unknown" sentinel (server sends 0xFF -> -1, and
    // the field is initialized to -1), so render a full bar instead of an empty one.
    const float clampedHealth = (health < 0.f) ? 1.f : health;
    const int stepHP = (int)(clampedHealth * steps);

    // Filled health segments.
    for (int k = 0; k < stepHP; ++k)
    {
        RenderColorQuadARGB(
            (float)(x + borderWidth + (k * widthPerStep)),
            (float)(y + borderHeight),
            widthPerStep - stepSeparatorWidth,
            2.f,
            0xFFFA0A00u);
    }
    DisableAlphaBlend();
}
}

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

SEASON3B::CNewUINameWindow::CNewUINameWindow()
{
    m_pNewUIMng = NULL;
    m_Pos.x = m_Pos.y = 0;

    m_bShowItemName = false;
    m_bShowMonsterHealthBar = false;
}

SEASON3B::CNewUINameWindow::~CNewUINameWindow()
{
    Release();
}

bool SEASON3B::CNewUINameWindow::Create(CNewUIManager* pNewUIMng, int x, int y)
{
    if (NULL == pNewUIMng)
        return false;

    m_pNewUIMng = pNewUIMng;
    m_pNewUIMng->AddUIObj(SEASON3B::INTERFACE_NAME_WINDOW, this);

    SetPos(x, y);


    Show(true);

    return true;
}

void SEASON3B::CNewUINameWindow::Release()
{
    if (m_pNewUIMng)
    {
        m_pNewUIMng->RemoveUIObj(this);
        m_pNewUIMng = NULL;
    }
}

void SEASON3B::CNewUINameWindow::SetPos(int x, int y)
{
    m_Pos.x = x;
    m_Pos.y = y;
}

bool SEASON3B::CNewUINameWindow::UpdateMouseEvent()
{
    return true;
}

bool SEASON3B::CNewUINameWindow::UpdateKeyEvent()
{
    if (SEASON3B::IsPress(VK_MENU) == true)
    {
        m_bShowItemName = !m_bShowItemName;
    }

    if (SEASON3B::IsPress(VK_F8) == true)
    {
        m_bShowMonsterHealthBar = !m_bShowMonsterHealthBar;
    }

    return true;
}

bool SEASON3B::CNewUINameWindow::Update()
{
    return true;
}

bool SEASON3B::CNewUINameWindow::Render()
{
    EnableAlphaTest();
    RenderName();
    RenderTimes();
    matchEvent::RenderMatchTimes();
    UI::Chat::RenderBooleans();
    RenderMonsterHealthBars();
    RenderQuestMarkers();
    DrawPersonalShopTitleImp();
    DisableAlphaBlend();

    return true;
}

void SEASON3B::CNewUINameWindow::RenderName()
{
    if (g_bGMObservation == true)
    {
        for (int i = 0; i < MAX_CHARACTERS_CLIENT; i++)
        {
            CHARACTER* c = &CharactersClient[i];
            OBJECT* o = &c->Object;
            if (o->Live && o->Kind == KIND_PLAYER)
            {
                if (IsShopTitleVisible(c) == false)
                {
                    UI::Chat::CreateChat(c->ID, L"", c);
                }
            }
        }
    }

#ifndef GUILD_WAR_EVENT
    if (gMapManager.InChaosCastle() == true && (SelectedNpc != -1 || SelectedCharacter != -1))
    {
        return;
    }
#endif//GUILD_WAR_EVENT

    if (SelectedItem != -1 || SelectedNpc != -1 || SelectedCharacter != -1)
    {
        if (SelectedNpc != -1)
        {
            CHARACTER* c = &CharactersClient[SelectedNpc];
            OBJECT* o = &c->Object;
            UI::Chat::CreateChat(c->ID, L"", c);
        }
        else if (SelectedCharacter != -1)
        {
            CHARACTER* c = &CharactersClient[SelectedCharacter];

            OBJECT* o = &c->Object;
            if (o->Kind == KIND_MONSTER)
            {
                g_pRenderText->SetTextColor(255, 230, 200, 255);
                g_pRenderText->SetBgColor(100, 0, 0, 255);
                g_pRenderText->RenderText(320, 2, c->ID, 0, 0, RT3_WRITE_CENTER);

                if (UI::Combat::HealthBar::ShouldRenderSelected(c->HealthStatus))
                {
                    // Full-width bar centered under the selected monster's name.
                    DrawHealthBar(320, 15, c->HealthStatus, 20, 1.f);
                }
            }
            else
#ifdef ASG_ADD_GENS_SYSTEM
#ifndef PBG_MOD_STRIFE_GENSMARKRENDER
                if (!::IsStrifeMap(World) || Hero->m_byGensInfluence == c->m_byGensInfluence)
#endif //PBG_MOD_STRIFE_GENSMARKRENDER
#endif	// ASG_ADD_GENS_SYSTEM
                {
                    if (IsShopTitleVisible(c) == false)
                    {
                        UI::Chat::CreateChat(c->ID, L"", c);
                    }
                }
        }
        else if (SelectedItem != -1)
        {
#ifdef _EDITOR
            if (DevEditor_ShouldRenderItemLabels())
#endif
                RenderItemName(SelectedItem, &Items[SelectedItem].Object, &Items[SelectedItem].Item, false);
        }
    }

    if (m_bShowItemName || SEASON3B::IsRepeat(VK_MENU))
    {
#ifdef _EDITOR
        bool renderLabels = DevEditor_ShouldRenderItemLabels();
#else
        bool renderLabels = true;
#endif

        if (renderLabels)
        {
            for (int i = 0; i < MAX_ITEMS; i++)
            {
                OBJECT* o = &Items[i].Object;
                if (o->Live)
                {
                    if (o->Visible && i != SelectedItem)
                    {
                        RenderItemName(i, o, &Items[i].Item, true);
                    }
                }
            }
        }
    }
}

void SEASON3B::CNewUINameWindow::RenderMonsterHealthBars()
{
    if (!m_bShowMonsterHealthBar)
        return;

    for (int i = 0; i < MAX_CHARACTERS_CLIENT; i++)
    {
        CHARACTER* c = &CharactersClient[i];
        OBJECT* o = &c->Object;

        if (!o->Live || !o->Visible || o->Alpha <= 0.f || c->Dead > 0 || o->Kind != KIND_MONSTER)
            continue;

        vec3_t Position;
        Vector(o->Position[0], o->Position[1], o->Position[2] + o->BoundingBoxMax[2] + 60.f, Position);

        int ScreenX, ScreenY;
        vec3_t transformPos;
        VectorTransform(Position, g_Camera.Matrix, transformPos);
        if (transformPos[2] >= 0)
            continue;

        CameraProjection::WorldToScreen(g_Camera, Position, &ScreenX, &ScreenY);

        if (ScreenX < -100 || ScreenY < -100 || ScreenX > (REFERENCE_WIDTH + 100) || ScreenY > (REFERENCE_HEIGHT + 100))
            continue;

        // Bar fixed at ~3/7 of the original width, with 8 segments so each one
        // stays close to the original thickness (see DrawHealthBar for geometry).
        DrawHealthBar(ScreenX, ScreenY, c->HealthStatus, 8, 3.f / 7.f);
    }
}

namespace
{
// Vertices further than this from the head joint, looking from above, are not the head: staffs, banners, shoulders.
constexpr float HeadRadius = 25.f;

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

// Finds the top of the npc's head, relative to the point it stands on. False, if the model has no head.
bool FindHeadTop(const CHARACTER& c, const OBJECT& o, vec3_t headTop)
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

    Vector(joint[0] * o.Scale, joint[1] * o.Scale, top * o.Scale, headTop);
    return true;
}
} // namespace

void SEASON3B::CNewUINameWindow::RenderQuestMarkers()
{
    constexpr float MarkerHeight = 21.f; // in the 640x480 reference space
    constexpr float HeadGap = 42.f;      // world units between the top of the head and the marker
    constexpr float BobHeight = 2.f;
    constexpr float SwayAngle = 0.5f; // radians to each side

    static std::vector<UI::QuestMarker::Point> points;
    static std::vector<mu::Vertex2D> vertices;

    bool prepared = false;
    for (int i = 0; i < MAX_CHARACTERS_CLIENT; i++)
    {
        CHARACTER* c = &CharactersClient[i];
        OBJECT* o = &c->Object;

        if (!o->Live || !o->Visible || o->Alpha <= 0.f || c->Dead > 0 || o->Kind != KIND_NPC)
            continue;

        const BYTE marker = g_QuestMng.GetNpcMarker(static_cast<WORD>(c->MonsterIndex));
        if (marker == 0)
            continue;

        vec3_t headTop;
        if (!FindHeadTop(*c, *o, headTop))
            Vector(0.f, 0.f, o->BoundingBoxMax[2], headTop);

        // The head moves with the npc's animation. The marker follows it slowly, so that it does not wobble.
        static vec3_t anchor[MAX_CHARACTERS_CLIENT] = {};
        static int anchorOwner[MAX_CHARACTERS_CLIENT] = {};
        const bool isNew = anchorOwner[i] != c->MonsterIndex;
        anchorOwner[i] = c->MonsterIndex;
        const float follow = isNew ? 1.f : 0.03f * FPS_ANIMATION_FACTOR;
        for (int axis = 0; axis < 3; ++axis)
        {
            anchor[i][axis] += (headTop[axis] - anchor[i][axis]) * (std::min)(follow, 1.f);
        }

        // The anchor is fixed above the head. The floating is added on the screen afterwards, so that it goes
        // exactly straight up and down, whatever the perspective does at the sides of the screen.
        vec3_t Position;
        Vector(o->Position[0] + anchor[i][0], o->Position[1] + anchor[i][1], o->Position[2] + anchor[i][2] + HeadGap,
               Position);

        vec3_t transformPos;
        VectorTransform(Position, g_Camera.Matrix, transformPos);
        if (transformPos[2] >= 0)
            continue;

        // The same projection as CameraProjection::WorldToScreen, but without rounding to whole pixels,
        // so that the marker moves smoothly.
        const float screenX = (-(transformPos[0] / g_Camera.PerspectiveX / transformPos[2]) + g_Camera.ScreenCenterX) *
                              REFERENCE_WIDTH / static_cast<float>(WindowWidth);
        const float bob = static_cast<float>(sin(WorldTime * 0.004)) * BobHeight;
        const float screenY =
            bob + ((transformPos[1] / g_Camera.PerspectiveY / transformPos[2]) + g_Camera.ScreenCenterY) *
                      REFERENCE_HEIGHT / static_cast<float>(WindowHeight);
        if (screenX < -100.f || screenY < -100.f || screenX > (REFERENCE_WIDTH + 100) ||
            screenY > (REFERENCE_HEIGHT + 100))
            continue;

        if (!prepared)
        {
            EnableAlphaTest();
            DisableTexture();
            prepared = true;
        }

        // Marker 1 is a quest to take (question mark), marker 2 one to hand in (exclamation mark).
        const auto shape = marker == 2 ? UI::QuestMarker::Shape::Exclamation : UI::QuestMarker::Shape::Question;
        // A gentle turn to both sides keeps the shape readable. Neighbouring npcs don't turn in step.
        const float yaw = SwayAngle * static_cast<float>(sin(WorldTime * 0.0018 + static_cast<double>(i) * 0.7));
        UI::QuestMarker::BuildMarker(shape, yaw, ConvertPositionX(screenX),
                                     static_cast<float>(WindowHeight) - ConvertPositionY(screenY),
                                     ConvertY(MarkerHeight), points);

        vertices.clear();
        for (const auto& point : points)
        {
            vertices.push_back({point.x, point.y, 0.f, 0.f, point.color});
        }
        // The renderer takes a limited number of quads in one call.
        constexpr std::size_t BatchVertices = 4096 * 4;
        for (std::size_t first = 0; first < vertices.size(); first += BatchVertices)
        {
            const std::size_t count = (std::min)(BatchVertices, vertices.size() - first);
            mu::GetRenderer().RenderQuad2D({vertices.data() + first, count}, 0u);
        }
    }

    if (prepared)
    {
        EndRenderColor();
    }
}

float SEASON3B::CNewUINameWindow::GetLayerDepth()
{
    return 1.0f;
}
