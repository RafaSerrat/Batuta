# The music side of Sonotation 0.7's engine (harmony, keys and modes, chords,
# MIDI files, arranger), shared with Batuta. Plain C++17, no JUCE.
cmake_minimum_required(VERSION 3.16)
if(TARGET orchmusic)
  return()
endif()
add_library(orchmusic STATIC src/Harmony.cpp src/MidiFile.cpp src/Orchestration.cpp src/Arranger.cpp)
target_include_directories(orchmusic PUBLIC include)
target_compile_features(orchmusic PUBLIC cxx_std_17)
set_target_properties(orchmusic PROPERTIES POSITION_INDEPENDENT_CODE ON)
