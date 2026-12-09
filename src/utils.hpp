// utils.hpp - small helpers for cleaning and validating user input.
#pragma once
#include <cctype>
#include <string>

namespace util {

// Remove leading/trailing blanks and collapse runs of blanks into one space.
inline std::string trimCollapse(const std::string& s) {
    std::string out;
    bool pendingSpace = false;
    for (unsigned char c : s) {
        if (std::isspace(c)) {
            pendingSpace = !out.empty();
        } else {
            if (pendingSpace) { out += ' '; pendingSpace = false; }
            out += static_cast<char>(c);
        }
    }
    return out;
}

inline std::string toLower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// Key used inside the trie: trimmed, single-spaced, lower-case.
inline std::string normalizeKey(const std::string& raw) {
    return toLower(trimCollapse(raw));
}

// Same as normalizeKey, but keeps ONE trailing space so that typing
// "aarav " (first name + space) still narrows the suggestions.
inline std::string normalizePrefix(const std::string& raw) {
    std::string key = normalizeKey(raw);
    if (!key.empty() && !raw.empty() && std::isspace(static_cast<unsigned char>(raw.back())))
        key += ' ';
    return key;
}

// Returns "" when the (already trimmed) name is valid, otherwise an error message.
inline std::string validateName(const std::string& clean) {
    if (clean.empty()) return "Name cannot be empty.";
    if (clean.size() > 50) return "Name is too long (maximum 50 characters).";
    for (unsigned char c : clean) {
        bool ok = std::isalnum(c) || c == ' ' || c == '-' || c == '.' || c == '\'';
        if (!ok)
            return std::string("Invalid character '") + static_cast<char>(c) +
                   "' (allowed: letters, digits, space, - . ').";
    }
    return "";
}

// Phone is optional. If given it must be exactly 10 digits.
inline std::string validatePhone(const std::string& p) {
    if (p.empty()) return "";
    if (p.size() != 10) return "Phone must be exactly 10 digits.";
    for (unsigned char c : p)
        if (!std::isdigit(c)) return "Phone must contain digits only.";
    return "";
}

}  // namespace util
