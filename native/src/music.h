// Soundtracks, see music.cpp.
#pragma once
#include <string>
#include <vector>

namespace mg {
int music_count();
const char* music_name(int index);
const char* music_group(int index);
const char* music_about(int index);
bool music_make(const std::string& name, std::vector<float>& stereo, int& rate); // takes a moment
} // namespace mg
