// SPDX-FileCopyrightText: 2026 chengzhi23 <thanhtranngoc2211@gmail.com>
// SPDX-License-Identifier: BSD-3-Clause

#include <cstdlib>
#include <string>

#include "base/file.h"
#include "pages/privacy/quicksearchconfig.h"
#include "scenario.h"

using cutefish::ui::TestDriver;

TEST(PrivacyPage, TheConversationsSwitchTurnsQuickSearchOff)
{
    char scratch[] = "/tmp/settings-privacy-XXXXXX";
    ASSERT_TRUE(mkdtemp(scratch));
    const std::string config = std::string(scratch) + "/quicksearch.conf";
    settings::setQuickSearchConfigPath(config);
    EXPECT_TRUE(settings::searchesAgentConversations());

    Scenario scenario("privacy");
    TestDriver& driver = scenario.driver;
    ASSERT_TRUE(driver.shows("privacy:agentConversations"));
    driver.click("privacy:agentConversationsSwitch");
    EXPECT_FALSE(settings::searchesAgentConversations());
    const std::optional<std::string> written = cutefish::base::file::read(config);
    ASSERT_TRUE(written);
    EXPECT_NE(std::string::npos, written->find("[AgentConversations]\nEnabled=false"));

    driver.click("privacy:agentConversationsSwitch");
    EXPECT_TRUE(settings::searchesAgentConversations());
}
