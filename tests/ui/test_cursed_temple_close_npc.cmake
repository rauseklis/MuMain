# The Illusion Temple (Cursed Temple) entry window must tell the server the NPC
# dialog has closed on every close path, or the server keeps the player flagged
# as talking and ignores every other NPC until a map change. Source inspection
# guards the contract itself, not a particular implementation shape.
cmake_minimum_required(VERSION 3.25)

if(NOT DEFINED MU_CURSED_TEMPLE_SOURCE)
    message(FATAL_ERROR "MU_CURSED_TEMPLE_SOURCE must be set")
endif()

file(READ "${MU_CURSED_TEMPLE_SOURCE}" source)

# Drop comments so a mention in a comment can neither satisfy nor break the check.
string(REGEX REPLACE "//[^\n\r]*" "" source "${source}")
string(REGEX REPLACE "/\\*([^*]|\\*+[^*/])*\\*+/" "" source "${source}")

set(hide_pattern "Hide\\(SEASON3B::INTERFACE_CURSEDTEMPLE_NPC\\)")
set(paired_pattern "SendCloseNpcRequest\\(\\)[ \t\r\n;]*g_pNewUISystem->Hide\\(SEASON3B::INTERFACE_CURSEDTEMPLE_NPC\\)")

# Every close path must hide the window, so the hides are the close paths.
string(REGEX MATCHALL "${hide_pattern}" hides "${source}")
list(LENGTH hides hide_count)
if(hide_count EQUAL 0)
    message(FATAL_ERROR "No Cursed Temple window close found; the contract test is stale")
endif()

# Blank out the close paths that first notify the server; any hide still left
# standing closes the window without a SendCloseNpcRequest in front of it.
# (Counting is avoided on purpose: a matched run contains ';', which a CMake
# list would split and miscount.)
string(REGEX REPLACE "${paired_pattern}" "SERVER_NOTIFIED" guarded "${source}")
if(guarded MATCHES "${hide_pattern}")
    message(FATAL_ERROR
        "A Cursed Temple (Illusion Temple) window close hides the window without "
        "sending SendCloseNpcRequest first. Every close must send it, or other "
        "NPCs lock up until a map change.")
endif()
