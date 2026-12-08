#pragma once

#include <cstdint>
#include <string>
#include <vector>

struct InputClosed {};

enum class Tone { Plain, Accent, Success, Warning, Danger, Muted };

namespace console {

void init();
void clear();
std::string paint(const std::string& text, Tone tone);
void header(const std::string& title);
void table(const std::vector<std::string>& headers,
           const std::vector<std::vector<std::string>>& rows,
           const std::vector<Tone>& tones = {});
void message(const std::string& text, Tone tone);
void pause();

std::string readText(const std::string& label);
int readInt(const std::string& label, int minimum, int maximum);
std::int64_t readMoney(const std::string& label);

}
