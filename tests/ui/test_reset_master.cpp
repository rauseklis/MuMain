// Raymond the Reset Master: the delivered model opens with the client's own loader, idles and bows. Spawning him needs
// the game's renderer and is not covered here.
#include "App/stdafx.h"
#include "Engine/Object/ZzzCharacter.h"
#include "GameLogic/NPCs/ResetMaster.h"
#include "Render/Models/ZzzBMD.h"

#include <doctest.h>
#include <filesystem>
#include <memory>
#include <string>

namespace Npc = GameLogic::NPCs::ResetMaster;

namespace
{
constexpr int TalkKey = 4321;

// One loaded model and one character wearing it, for as long as a test case runs.
struct Fixture
{
    std::unique_ptr<BMD[]> models = std::make_unique<BMD[]>(MODEL_NPC_RESET_MASTER + 1);
    std::unique_ptr<CHARACTER[]> characters = std::make_unique<CHARACTER[]>(MAX_CHARACTERS_CLIENT);
    BMD* previousModels = Models;
    CHARACTER* previousCharacters = CharactersClient;

    Fixture()
    {
        Models = models.get();
        CharactersClient = characters.get();
        const std::filesystem::path folder = std::filesystem::path(MU_RESET_MASTER_ASSETS) / "Data" / "NPC" / "";
        REQUIRE(Models[MODEL_NPC_RESET_MASTER].Open2(folder.wstring().c_str(), L"Raymond.bmd"));
        CHARACTER& npc = CharactersClient[0];
        npc.Key = TalkKey;
        npc.Object.Live = true;
        npc.Object.Type = MODEL_NPC_RESET_MASTER;
        npc.Object.CurrentAction = Npc::ActionIdle;
    }

    ~Fixture()
    {
        Models = previousModels;
        CharactersClient = previousCharacters;
    }

    OBJECT& Object()
    {
        return CharactersClient[0].Object;
    }
};
} // namespace

TEST_CASE_FIXTURE(Fixture, "the delivered model has its meshes and three clips")
{
    const BMD& model = Models[MODEL_NPC_RESET_MASTER];
    CHECK(model.NumBones == 21);
    CHECK(model.NumMeshs == 13);
    REQUIRE(model.NumActions == Npc::ActionCount);
    CHECK(model.Actions[Npc::ActionIdle].NumAnimationKeys == 40);
    CHECK(model.Actions[Npc::ActionReversal].NumAnimationKeys == 32);
    CHECK(model.Actions[Npc::ActionGreeting].NumAnimationKeys == 25);
}

TEST_CASE_FIXTURE(Fixture, "a flourish or bow goes back to idle, and idle sometimes starts the flourish")
{
    for (const int finished : {Npc::ActionReversal, Npc::ActionGreeting})
    {
        Object().CurrentAction = finished;
        Npc::ChooseNextAction(&Object());
        CHECK(Object().CurrentAction == Npc::ActionIdle);
    }

    int reversals = 0;
    constexpr int Trials = 400;
    for (int i = 0; i < Trials; ++i)
    {
        Object().CurrentAction = Npc::ActionIdle;
        Npc::ChooseNextAction(&Object());
        REQUIRE(Object().CurrentAction != Npc::ActionGreeting);
        reversals += Object().CurrentAction == Npc::ActionReversal ? 1 : 0;
    }
    CHECK(reversals > 0);
    CHECK(reversals < Trials / 2);
}

TEST_CASE_FIXTURE(Fixture, "he bows once per talk, and only the Reset Master who is still there")
{
    Npc::RememberTalkTarget(0); // the index of the fixture NPC, whose key is TalkKey
    Npc::Greet();
    CHECK(Object().CurrentAction == Npc::ActionGreeting);

    Object().CurrentAction = Npc::ActionIdle;
    Npc::Greet();
    CHECK(Object().CurrentAction == Npc::ActionIdle);

    Npc::RememberTalkTarget(0); // the index of the fixture NPC, whose key is TalkKey
    Object().Live = false;
    Npc::Greet();
    CHECK(Object().CurrentAction == Npc::ActionIdle);

    Object().Live = true;
    Object().Type = MODEL_PLAYER;
    Npc::RememberTalkTarget(0); // the index of the fixture NPC, whose key is TalkKey
    Npc::Greet();
    CHECK(Object().CurrentAction == Npc::ActionIdle);
}
