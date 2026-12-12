#pragma once
#include <cwctype>
#include <string>
#include <vector>

namespace keyflow {
struct ProfileMenuRow {
    std::wstring label;
    unsigned command = 0;
    bool checked = false, danger = false, separator = false;
    float width = 272;
};
inline int nextProfileRow(const std::vector<ProfileMenuRow>& rows, int selected, int direction) {
    const int count = static_cast<int>(rows.size());
    if (!count || !direction) return -1;
    int index = selected < 0 ? (direction > 0 ? -1 : count) : selected;
    for (int n = 0; n < count; ++n) {
        index = (index + (direction > 0 ? 1 : -1) + count) % count;
        if (!rows[index].separator && rows[index].command) return index;
    }
    return -1;
}
inline int findProfileInitial(const std::vector<ProfileMenuRow>& rows, int selected, wchar_t key) {
    const int count = static_cast<int>(rows.size());
    for (int n = 1; n <= count; ++n) {
        const int index = (selected + n + count) % count;
        const auto& row = rows[index];
        if (!row.separator && row.command && !row.label.empty() &&
            std::towupper(row.label.front()) == std::towupper(key)) return index;
    }
    return -1;
}
}
