mu_add_test(
    NAME king_mace_name_style_tests
    SOURCES test_king_mace_name_style.cpp
)

mu_add_test(
    NAME quick_drop_tests
    SOURCES
        test_quick_drop.cpp
        ${CMAKE_SOURCE_DIR}/src/source/GameLogic/Items/QuickDrop.cpp
)

mu_add_test(
    NAME input_box_config_tests
    SOURCES test_input_box_config.cpp
    LINK_LIBS MuClient
)

mu_add_test(
    NAME text_search_tests
    SOURCES
        test_text_search.cpp
        ${CMAKE_SOURCE_DIR}/src/source/UI/Legacy/TextSearch.cpp
)

add_test(
    NAME no_legacy_text_measurement
    COMMAND ${CMAKE_COMMAND}
        -DSOURCE_DIR=${CMAKE_SOURCE_DIR}/src/source
        -P ${CMAKE_CURRENT_SOURCE_DIR}/test_no_legacy_text_measurement.cmake
)

add_test(
    NAME inventory_window_captures_hover
    COMMAND ${CMAKE_COMMAND}
        -DMU_INVENTORY_SOURCE=${CMAKE_SOURCE_DIR}/src/source/UI/NewUI/Inventory/NewUIMyInventory.cpp
        -P ${CMAKE_CURRENT_SOURCE_DIR}/test_inventory_mouse_capture.cmake
)

add_test(
    NAME cursed_temple_closes_npc_dialog
    COMMAND ${CMAKE_COMMAND}
        -DMU_CURSED_TEMPLE_SOURCE=${CMAKE_SOURCE_DIR}/src/source/UI/NewUI/Events/NewUICursedTempleEnter.cpp
        -P ${CMAKE_CURRENT_SOURCE_DIR}/test_cursed_temple_close_npc.cmake
)

add_test(
    NAME npc_name_assets
    COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/test_npc_name_assets.py"
            "${CMAKE_SOURCE_DIR}"
)

mu_add_test(
    NAME npc_name_storage_tests
    SOURCES
        test_npc_name_storage.cpp
        ${CMAKE_SOURCE_DIR}/src/source/Core/Text/WideString.cpp
)

mu_add_test(
    NAME experience_bar_tests
    SOURCES
        test_experience_bar.cpp
        ${CMAKE_SOURCE_DIR}/src/source/UI/NewUI/HUD/ExperienceBar.cpp
)

mu_add_test(
    NAME monster_health_bar_tests
    SOURCES
        test_monster_health_bar.cpp
        ${CMAKE_SOURCE_DIR}/src/source/UI/Combat/MonsterHealthBar.cpp
)

mu_add_test(
    NAME ui_scaling_tests
    SOURCES
        test_ui_scaling.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS MuClient
)

add_test(
    NAME display_settings_contract
    COMMAND "${CMAKE_COMMAND}"
        "-DMU_CONFIG_CONSTANTS=${CMAKE_SOURCE_DIR}/src/source/Data/GameConfig/GameConfigConstants.h"
        "-DMU_CONFIG_SOURCE=${CMAKE_SOURCE_DIR}/src/source/Data/GameConfig/GameConfig.cpp"
        "-DMU_WINMAIN_SOURCE=${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp"
        "-DMU_CONSOLE_SOURCE=${CMAKE_SOURCE_DIR}/src/source/Core/Utilities/Log/muConsoleDebug.cpp"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/test_display_settings_contract.cmake"
)

mu_add_test(
    NAME character_name_lifecycle_tests
    SOURCES test_character_name_lifecycle.cpp
    LINK_LIBS MuClient
)

mu_add_test(
    NAME item_creation_params_tests
    SOURCES
        test_item_creation_params.cpp
        ${CMAKE_SOURCE_DIR}/src/source/UI/NewUI/Inventory/ItemDataParser.cpp
)

mu_add_test(
    NAME auction_model_tests
    SOURCES
        test_auction_model.cpp
        test_auction_sell_draft.cpp
        test_auction_taxonomy.cpp
        ${CMAKE_SOURCE_DIR}/src/source/UI/NewUI/AuctionHouse/AuctionModel.cpp
        ${CMAKE_SOURCE_DIR}/src/source/UI/NewUI/AuctionHouse/AuctionTaxonomy.cpp
)

mu_add_test(
    NAME auction_wire_responses_tests
    SOURCES
        test_auction_wire_responses.cpp
        ${CMAKE_SOURCE_DIR}/src/source/UI/NewUI/AuctionHouse/AuctionModel.cpp
        ${CMAKE_SOURCE_DIR}/src/source/UI/NewUI/AuctionHouse/AuctionWireResponses.cpp
)

mu_add_test(
    NAME jewel_bank_model_tests
    SOURCES
        test_jewel_bank_model.cpp
        ${CMAKE_SOURCE_DIR}/src/source/UI/NewUI/JewelBank/JewelBankModel.cpp
)

mu_add_test(
    NAME master_skill_tree_layout_tests
    SOURCES test_master_skill_tree_layout.cpp
)

mu_add_test(
    NAME ancient_full_stats_tests
    SOURCES
        test_ancient_full_stats.cpp
        ${CMAKE_SOURCE_DIR}/src/source/GameLogic/Items/AncientSetFullStats.cpp
)

mu_add_test(
    NAME ancient_full_stats_tooltip_tests
    SOURCES
        test_ancient_full_stats_tooltip.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS MuClient
)

target_compile_definitions(ancient_full_stats_tooltip_tests PRIVATE
    MU_ANCIENT_TEST_ASSETS="${CMAKE_SOURCE_DIR}/src/bin"
)

mu_add_test(
    NAME reset_npc_model_tests
    SOURCES
        test_reset_npc_model.cpp
        ${CMAKE_SOURCE_DIR}/src/source/UI/NewUI/ResetNpc/ResetNpcModel.cpp
)

mu_add_test(
    NAME reset_master_tests
    SOURCES
        test_reset_master.cpp
        ${CMAKE_SOURCE_DIR}/src/source/App/Platform/Windows/Winmain.cpp
    LINK_LIBS MuClient
)

target_compile_definitions(reset_master_tests PRIVATE
    MU_RESET_MASTER_ASSETS="${CMAKE_SOURCE_DIR}/src/bin"
)

mu_add_test(
    NAME cherry_blossom_stacking_tests
    SOURCES
        test_cherry_blossom_stacking.cpp
        ${CMAKE_SOURCE_DIR}/src/source/GameLogic/Items/CherryBlossomBranches.cpp
)

add_test(
    NAME cherry_blossom_recipes
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/test_cherry_blossom_recipes.py"
)

mu_add_test(
    NAME top_left_bar_layout_tests
    SOURCES test_top_left_bar_layout.cpp
)

mu_add_test(
    NAME exp_hunt_bar_layout_tests
    SOURCES test_exp_hunt_bar_layout.cpp
)

mu_add_test(
    NAME quest_board_tests
    SOURCES test_quest_board.cpp
)

mu_add_test(
    NAME quest_items_tests
    SOURCES test_quest_items.cpp
 test_stack_pickup.cpp
)

mu_add_test(
    NAME quest_detail_tests
    SOURCES test_quest_detail.cpp
)

mu_add_test(
    NAME party_buff_layout_tests
    SOURCES test_party_buff_layout.cpp
)

mu_add_test(
    NAME test_quest_marker_model
    SOURCES
        test_quest_marker_model.cpp
        ${CMAKE_SOURCE_DIR}/src/source/UI/QuestMarker/QuestMarkerModel.cpp
)
