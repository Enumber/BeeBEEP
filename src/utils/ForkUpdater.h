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
// Fork addition (ENum): checks this fork's own GitHub releases.
//
//////////////////////////////////////////////////////////////////////

#ifndef BEEBEEP_FORKUPDATER_H
#define BEEBEEP_FORKUPDATER_H

#include "Config.h"

class QNetworkAccessManager;
class QNetworkReply;

// 查本改版自己的 GitHub Release，和 BEEBEEP_FORK_VERSION 比。
//
// 和上游的 Updater 是两回事：Updater 查的是 beebeep.net 上的原版，装上去会把
// 改版覆盖掉，所以在这个分支里默认关着。
//
// 铁律：查更新失败绝不能影响程序本身。没网、DNS 挂了、超时、GitHub 限流(403)、
// 还没发过 Release(404)、返回的不是 JSON——一律安静收场，只发 checkFinished()，
// 不弹任何错误框（用户手动点"检查更新"时除外，那种情况由调用方决定要不要提示）。
class ForkUpdater : public QObject
{
  Q_OBJECT

public:
  explicit ForkUpdater( QObject* parent = Q_NULLPTR );

  inline const QString& versionAvailable() const;
  inline const QString& releaseUrl() const;
  inline const QString& downloadUrl() const;
  inline bool hasError() const;

  // 版本号比较：a<b 返回 -1，相等 0，a>b 返回 1。
  //
  // 数字段按**数值**比较，所以 1.10 > 1.9——按字符串比会得出相反的错误结论，
  // 这是版本比较最经典的坑。"v" 前缀会被剥掉，位数不齐的短的一方补 0
  // （1.2 == 1.2.0）。带 "-beta" 这类后缀的算预发布，比同号正式版小。
  // 做成 static 是为了能脱离网络单独测。
  static int compareVersions( const QString& a, const QString& b );
  static bool isNewerThanCurrent( const QString& version_to_check );

signals:
  // 只有确实存在更新的版本时才发这个
  void updateAvailable( const QString& version, const QString& release_url );
  // 无论成功失败都会发，调用方用它清理 job
  void checkFinished();

public slots:
  void checkForUpdate();

private slots:
  void onReplyFinished( QNetworkReply* );

private:
  void parseRelease( const QByteArray& );

  QNetworkAccessManager* mp_manager;
  QString m_versionAvailable;
  QString m_releaseUrl;
  QString m_downloadUrl;
  bool m_hasError;

};

// Inline Functions
inline const QString& ForkUpdater::versionAvailable() const { return m_versionAvailable; }
inline const QString& ForkUpdater::releaseUrl() const { return m_releaseUrl; }
inline const QString& ForkUpdater::downloadUrl() const { return m_downloadUrl; }
inline bool ForkUpdater::hasError() const { return m_hasError; }

#endif // BEEBEEP_FORKUPDATER_H
