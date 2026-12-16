// SPDX-FileCopyrightText: 2026 chengzhi23 <thanhtranngoc2211@gmail.com>
// SPDX-License-Identifier: BSD-3-Clause

#include "pages/privacy/quicksearchconfig.h"

#include "base/paths.h"
#include "base/settings.h"

using namespace cutefish::base;

namespace settings {

namespace {

// The compositor's AgentHistory::kEnabledKey.
constexpr const char* kAgentConversationsKey = "AgentConversations/Enabled";

std::string& configPath()
{
    static std::string path = paths::cutefishConfig("quicksearch");
    return path;
}

} // namespace

std::string quickSearchConfigPath()
{
    return configPath();
}

void setQuickSearchConfigPath(std::string path)
{
    configPath() = std::move(path);
}

bool searchesAgentConversations()
{
    return Settings(configPath()).boolValue(kAgentConversationsKey, true);
}

void setSearchesAgentConversations(bool searches)
{
    Settings settings(configPath());
    settings.setValue(kAgentConversationsKey, searches);
    settings.sync();
}

} // namespace settings
