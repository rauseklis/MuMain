#pragma once

// The Dark Phoenix of Icarus (77) and the Azure Phoenix (1121), an event monster: the same model and effects, the
// Dark Phoenix at 80% size, the Azure Phoenix at 120% with blue flames (the Dark Phoenix texture with red and blue
// swapped, Data/Monster/PnixBlue.OZJ).

struct CHARACTER;

/// Whether the monster number is the Dark Phoenix or the Azure Phoenix (they look and attack alike).
bool IsPhoenixMonster(int monsterIndex);

/// The size of the phoenix monster.
float GetPhoenixScale(int monsterIndex);

/// Loads the blue flame texture of the Azure Phoenix (once). Called when an Azure Phoenix is created.
void LoadAzurePhoenixTexture();

/// While it lives, the shared Dark Phoenix model shows the blue flame texture if the character is an Azure Phoenix;
/// it gives the model its own texture back when it ends. Does nothing for other characters.
class AzurePhoenixTextureScope
{
public:
    explicit AzurePhoenixTextureScope(const CHARACTER* c);
    ~AzurePhoenixTextureScope();

    AzurePhoenixTextureScope(const AzurePhoenixTextureScope&) = delete;
    AzurePhoenixTextureScope& operator=(const AzurePhoenixTextureScope&) = delete;

private:
    bool m_swapped = false;
};
