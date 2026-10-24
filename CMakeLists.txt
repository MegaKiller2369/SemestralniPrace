# CMakeList.txt: Projekt CMake pro semestralka, sem přidejte logiku zdrojového
# kódu a definic specifickou pro projekt.
#
cmake_minimum_required (VERSION 3.10)

# Pokud je to podporováno, povolte Opětovné načítání za provozu pro kompilátory MSVC.
if (POLICY CMP0141)
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif()

project ("semestralka")

# Přidejte zdrojový kód ke spustitelnému souboru tohoto projektu.
add_executable (semestralka
  "semestralka.cpp" "semestralka.h"
  "questionparser.cpp" "questionparser.h"
  "utils.cpp" "utils.h"
)

if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET semestralka PROPERTY CXX_STANDARD 20)
endif()

# TODO: V případě potřeby přidejte testy a cíle instalace.
