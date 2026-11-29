#pragma once
#include "search.h"
// Search text is intentionally not persisted: it may contain sensitive document content.
search::Options loadSettings(const std::wstring& path);
bool saveSettings(const std::wstring& path, search::Options options);
