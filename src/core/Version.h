//////////////////////////////////////////////////////////////////////
//
// BeeBEEP Copyright (C) 2010-2021 Marco Mastroddi
//
// BeeBEEP is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published
// by the Free Software Foundation, either version 3 of the License,
// or (at your option) any later version.
//
// BeeBEEP is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with BeeBEEP. If not, see <http://www.gnu.org/licenses/>.
//
// Author: Marco Mastroddi <marco.mastroddi(AT)gmail.com>
//
// $Id$
//
//////////////////////////////////////////////////////////////////////

#ifndef BEEBEEP_VERSION_H
#define BEEBEEP_VERSION_H

const char BEEBEEP_NAME[] = "BeeBEEP";
const char BEEBEEP_ORGANIZATION[] = "MarcoMastroddiSW";
const char BEEBEEP_ORGANIZATION_DOMAIN[] = "beebeep.net";
const char BEEBEEP_DNS_RECORD[] = "_beebeep._tcp";
const char BEEBEEP_WEBSITE[] = "https://www.beebeep.net/";
const char BEEBEEP_DOWNLOAD_WEBSITE[] = "download";
const char BEEBEEP_DONATE_WEBSITE[] = "donate";
const char BEEBEEP_HELP_WEBSITE[] = "help";
const char BEEBEEP_LANGUAGE_WEBSITE[] = "language";
const char BEEBEEP_NEWS_WEBSITE[] = "news";
const char BEEBEEP_CHECK_VERSION_WEBSITE[] = "check_version.php";
const char BEEBEEP_LAST_VERSION_FILE[] = "last_version.php";
const char BEEBEEP_FACT_WEBSITE[] = "fact";
const char BEEBEEP_TIPS_WEBSITE[] = "tips";
const char BEEBEEP_FAQ_WEBSITE[] = "faq";
const char BEEBEEP_GA_TRACKING_ID[] = "UA-57878696-4";
const char BEEBEEP_GA_URL[] = "https://www.google-analytics.com/collect";
const char BEEBEEP_GA_EVENT_VERSION[] = "1";
const char HUNSPELL_VERSION[] = "1.7.0";
const char BEEBEEP_VERSION[] = "5.8.5";
const int BEEBEEP_PROTO_VERSION = 95;
const int BEEBEEP_SETTINGS_VERSION = 18;
const int BEEBEEP_BUILD = 1545;

// --- Modified version / 改版标识 (GPL-3 section 5(a)) -------------------------
// This is a modified version of BeeBEEP, not the original program.
// 本改版自己的版本号。上游的 BEEBEEP_VERSION / BEEBEEP_PROTO_VERSION /
// BEEBEEP_SETTINGS_VERSION 一律不动：它们决定局域网里和其他 BeeBEEP 客户端的
// 协议兼容性，改了就连不上别人。
const char BEEBEEP_FORK_NAME[] = "ENum";
const char BEEBEEP_FORK_VERSION[] = "1.5";
const char BEEBEEP_FORK_DATE[] = "2026-07";
const char BEEBEEP_FORK_URL[] = "https://github.com/Enumber/BeeBEEP";

// 改版自己的自动更新：查的是本改版的 GitHub Release，不是上游 beebeep.net。
// 上游那套检查（BEEBEEP_CHECK_VERSION_WEBSITE）在这里默认关着——它只会把用户
// 指向没改过的原版安装包，装上去等于把改版覆盖掉。
// BEEBEEP_FORK_VERSION 是唯一的版本号来源：发版时改上面那一行 + 打同名 tag。
const char BEEBEEP_FORK_REPO[] = "Enumber/BeeBEEP";
const char BEEBEEP_FORK_API_LATEST[] = "https://api.github.com/repos/Enumber/BeeBEEP/releases/latest";
// Release 里 Linux 二进制包的文件名特征，用来从 assets 里挑出该下哪个
const char BEEBEEP_FORK_ASSET_HINT[] = "linux-x86_64";

#endif // BEEBEEP_VERSION_H

