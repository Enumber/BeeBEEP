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
// Fork addition (ENum): downloads the new release in the background and
// swaps the binary in at exit time.
//
//////////////////////////////////////////////////////////////////////

#ifndef BEEBEEP_FORKSELFUPDATE_H
#define BEEBEEP_FORKSELFUPDATE_H

#include "Config.h"

class QNetworkAccessManager;
class QNetworkReply;
class QFile;

// 退出时自动更新。
//
// 为什么要拆成"下载"和"替换"两步：**运行中的程序不能覆盖自己的可执行文件**。
// 所以新版在后台悄悄下好，只放在安装目录里当一个隐藏文件，什么都不动；真正的
// 替换发生在**程序退出的最后一刻**（Main.cpp 里事件循环返回之后），用户下次
// 打开就是新版了。整个过程不打断聊天、不弹任何东西。
//
// 三条底线：
//   1. 失败一律安静收场。没网、超时、GitHub 限流、tar 解不开、磁盘满——
//      都只写 qDebug，绝不弹框、绝不影响聊天。
//   2. **安装目录不可写就直接放弃**。装在 /opt 时目录属于 root，普通用户
//      当然写不了——那就当没这回事，绝不尝试提权（不调 sudo/pkexec/setuid，
//      一行都没有）。用户下次自己 sudo 跑 install.sh 即可。
//   3. 只碰可执行文件本身。beebeep.ini、beebeep.dat、聊天记录一概不动，
//      被换掉的旧二进制先备份成 beebeep.bak.auto-<旧版本>。
class ForkSelfUpdate : public QObject
{
  Q_OBJECT

public:
  explicit ForkSelfUpdate( QObject* parent = Q_NULLPTR );

  void setDownload( const QString& download_url, const QString& version );

  // --- 静态部分：不依赖实例，退出路径上也能调用 ---

  // 这套自动更新只针对 Linux 的 tar.gz 发布包（Release 里就只有这一个二进制包）。
  static bool isSupportedPlatform();

  // 安装目录能不能写。注意查的是**目录**不是文件：Unix 下能不能替换一个文件
  // 取决于所在目录的写权限，跟文件自己属于谁无关（rename/unlink 是目录操作）。
  // 而且这里是真的去建一个临时文件试试——access(2) 那套对 ACL、只读挂载、
  // 容器里的 overlay 都可能给出乐观的错误答案。
  static bool installDirectoryIsWritable();

  // 已经下好、等着退出时装上去的版本；没有就是空串。
  static QString stagedVersion();
  static bool hasStagedUpdate();

  // **退出那一刻**调用这一个函数就够了。没有待装的更新就立刻返回。
  static void applyStagedUpdate();

  // 上次运行如果是崩溃/被 kill 掉的，安装目录里可能留下没用上的暂存文件。
  // 启动时清一遍，别让它们越攒越多。
  static void removeStaleStagedFiles();

signals:
  // 无论成功失败都会发，调用方用它清理 job
  void downloadFinished();

public slots:
  void startDownload();

private slots:
  void onReadyRead();
  void onReplyFinished();
  void onStalled();

private:
  void giveUp( const QString& reason );
  bool extractAndStage();

  QNetworkAccessManager* mp_manager;
  QNetworkReply* mp_reply;
  QFile* mp_file;
  QString m_downloadUrl;
  QString m_version;
  QString m_workDir;
  QString m_archivePath;
  bool m_finished;

};

#endif // BEEBEEP_FORKSELFUPDATE_H
