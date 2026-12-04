
#pragma once


// Simple helper to conditionally print debug information with optional indentation.
namespace PrintHelper {
constexpr int INDENT_BLOCK = 3;
constexpr int INDENT_JET = 4;
constexpr int INDENT_DETAIL = 5;
constexpr int INDENT_STEP = 6;
template<typename... Args>
void printDebug(bool enable, int indent, const Args&... args) {
    if (!enable) return;
    for (int i = 0; i < indent; ++i) std::cout.put(' ');
    (std::cout << ... << args) << '\n';
}
}//namespace
