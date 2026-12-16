// SPDX-FileCopyrightText: 2026 chengzhi23 <thanhtranngoc2211@gmail.com>
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include <string>

namespace settings {

// The compositor's Quick Search reads ~/.config/cutefish/quicksearch.conf
// each time it opens.
std::string quickSearchConfigPath();
void setQuickSearchConfigPath(std::string path);

// Whether Quick Search finds Claude Code and Codex conversations; it does
// unless turned off.
bool searchesAgentConversations();
void setSearchesAgentConversations(bool searches);

} // namespace settings
