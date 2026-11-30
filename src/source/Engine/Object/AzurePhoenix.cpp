#include "stdafx.h"
#include "Engine/Object/AzurePhoenix.h"
#include "Engine/Object/ZzzCharacter.h"
#include "Render/Models/ZzzBMD.h"
#include "Render/Sprites/GlobalBitmap.h"

#include <algorithm>
#include <cstring>
#include <vector>

namespace
{
constexpr float DARK_PHOENIX_SCALE = 0.8f;
constexpr float AZURE_PHOENIX_SCALE = 1.2f;

// The blue flame texture, read as PnixBlue.OZJ.
constexpr const wchar_t* AZURE_TEXTURE_FILE = L"Data\\Monster\\PnixBlue.jpg";
// The flame texture of the phoenix model.
constexpr const char* PHOENIX_TEXTURE_NAME = "Pnix.jpg";

GLuint g_azureTexture = BITMAP_UNKNOWN;
bool g_azureTextureTried = false;
std::vector<GLuint> g_savedTextures;
} // namespace

bool IsPhoenixMonster(int monsterIndex)
{
    return monsterIndex == MONSTER_DARK_PHOENIX || monsterIndex == MONSTER_AZURE_PHOENIX;
}

float GetPhoenixScale(int monsterIndex)
{
    return monsterIndex == MONSTER_AZURE_PHOENIX ? AZURE_PHOENIX_SCALE : DARK_PHOENIX_SCALE;
}

void LoadAzurePhoenixTexture()
{
    if (g_azureTextureTried)
    {
        return;
    }

    g_azureTextureTried = true;
    g_azureTexture = Bitmaps.LoadImage(AZURE_TEXTURE_FILE, GL_LINEAR, GL_REPEAT);
    if (g_azureTexture == BITMAP_UNKNOWN)
    {
        g_ErrorReport.Write(L"Azure Phoenix: %ls is missing, it is drawn with the Dark Phoenix flames.\r\n",
                            AZURE_TEXTURE_FILE);
    }
}

AzurePhoenixTextureScope::AzurePhoenixTextureScope(const CHARACTER* c)
{
    if (c == nullptr || c->MonsterIndex != MONSTER_AZURE_PHOENIX || g_azureTexture == BITMAP_UNKNOWN)
    {
        return;
    }

    BMD& model = Models[MODEL_DARK_PHEONIX_SHIELD];
    if (model.NumMeshs <= 0 || model.IndexTexture == nullptr || model.Textures == nullptr)
    {
        return;
    }

    g_savedTextures.assign(model.IndexTexture, model.IndexTexture + model.NumMeshs);
    for (int i = 0; i < model.NumMeshs; ++i)
    {
        if (_stricmp(model.Textures[i].FileName, PHOENIX_TEXTURE_NAME) == 0)
        {
            model.IndexTexture[i] = g_azureTexture;
        }
    }
    m_swapped = true;
}

AzurePhoenixTextureScope::~AzurePhoenixTextureScope()
{
    if (!m_swapped)
    {
        return;
    }

    BMD& model = Models[MODEL_DARK_PHEONIX_SHIELD];
    const int count = std::min<int>(model.NumMeshs, static_cast<int>(g_savedTextures.size()));
    for (int i = 0; i < count; ++i)
    {
        model.IndexTexture[i] = g_savedTextures[i];
    }
}
