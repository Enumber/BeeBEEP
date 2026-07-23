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

#include "ForkSelfUpdate.h"
#include "ForkUpdater.h"
#include "Version.h"
#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QMutex>
#include <QMutexLocker>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QTimer>


namespace
{
  // 暂存文件的名字前缀，放在安装目录里（点开头，正常不碍眼）。
  // 之所以放在安装目录而不是 /tmp：
  //   ① 退出时的替换就只剩一次同目录 rename，是原子的、瞬间完成的，
  //      不会在"用户已经点了退出"的时刻去做一件可能慢、可能失败的跨分区拷贝；
  //   ② 能不能写这个目录，在下载**之前**就用真实写入验证过了，
  //      不会白下 25MB 才发现装不进去。
  const char* STAGED_PREFIX = ".beebeep-update-";

  // 下载超过这个大小一定是出了什么问题（正常包 ~22MB），停手。
  const qint64 MAX_DOWNLOAD_BYTES = 200LL * 1024 * 1024;
  // 二进制小于这个大小肯定不是 BeeBEEP
  const qint64 MIN_BINARY_BYTES = 1024 * 1024;
  // 多久没有收到任何数据就认为这条连接死了（不是总时限：只要还在往下走就一直等，
  // 慢网速的用户不该被砍掉）
  const int STALL_TIMEOUT_MS = 90000;

  QMutex g_staged_mutex;
  QString g_staged_path;
  QString g_staged_version;

  bool looksLikeElfBinary( const QString& file_path )
  {
    QFileInfo fi( file_path );
    if( !fi.exists() || fi.size() < MIN_BINARY_BYTES )
      return false;
    QFile f( file_path );
    if( !f.open( QIODevice::ReadOnly ) )
      return false;
    QByteArray magic = f.read( 4 );
    f.close();
    // \x7f E L F —— 解出来的要真是个可执行文件，不是 HTML 错误页或者别的东西
    return magic.size() == 4 && magic.at( 0 ) == '\x7f' && magic.mid( 1 ) == "ELF";
  }

  QString stagedFilePathFor( const QString& version )
  {
    return QDir( QCoreApplication::applicationDirPath() )
             .absoluteFilePath( QString::fromLatin1( STAGED_PREFIX ) + version );
  }
}


ForkSelfUpdate::ForkSelfUpdate( QObject* parent )
  : QObject( parent ), mp_manager( Q_NULLPTR ), mp_reply( Q_NULLPTR ), mp_file( Q_NULLPTR ),
    m_downloadUrl( "" ), m_version( "" ), m_workDir( "" ), m_archivePath( "" ), m_finished( false )
{
}

void ForkSelfUpdate::setDownload( const QString& download_url, const QString& version )
{
  m_downloadUrl = download_url;
  m_version = version;
}

bool ForkSelfUpdate::isSupportedPlatform()
{
#if defined( Q_OS_LINUX ) && !defined( Q_OS_ANDROID )
  return true;
#else
  // Windows 装的是 setup.exe、macOS 是 .dmg，都不是"换一个可执行文件"这么简单。
  return false;
#endif
}

bool ForkSelfUpdate::installDirectoryIsWritable()
{
  QString dir_path = QCoreApplication::applicationDirPath();
  if( dir_path.isEmpty() )
    return false;

  // 真写一个文件试试。QFileInfo::isWritable() 走的是 access(2)，对只读挂载、
  // ACL、容器 overlay 都可能给出乐观的错误答案，而我们赌不起——赌错了就是
  // 在用户点退出的那一刻才发现装不上。
  QString probe_path = QDir( dir_path ).absoluteFilePath( QString::fromLatin1( STAGED_PREFIX ) + "probe" );
  QFile probe( probe_path );
  if( !probe.open( QIODevice::WriteOnly ) )
    return false;
  bool ok = probe.write( "1" ) == 1;
  probe.close();
  QFile::remove( probe_path );
  return ok;
}

QString ForkSelfUpdate::stagedVersion()
{
  QMutexLocker locker( &g_staged_mutex );
  return g_staged_version;
}

bool ForkSelfUpdate::hasStagedUpdate()
{
  QMutexLocker locker( &g_staged_mutex );
  return !g_staged_path.isEmpty();
}

void ForkSelfUpdate::removeStaleStagedFiles()
{
  QDir dir( QCoreApplication::applicationDirPath() );
  QStringList filters;
  filters << ( QString::fromLatin1( STAGED_PREFIX ) + "*" );
  foreach( QString file_name, dir.entryList( filters, QDir::Files | QDir::Hidden ) )
  {
    QString file_path = dir.absoluteFilePath( file_name );
    if( QFile::remove( file_path ) )
      qDebug() << "Removed leftover update file:" << qPrintable( file_path );
  }
}

void ForkSelfUpdate::startDownload()
{
  if( m_downloadUrl.isEmpty() || m_version.isEmpty() )
  {
    giveUp( "download url or version is empty" );
    return;
  }

  // 建一个自己的临时目录放下载和解包的中间产物，走完就整个删掉
  QString work_dir = QDir::temp().absoluteFilePath( QString( "beebeep-update-%1-%2" )
                                                      .arg( QCoreApplication::applicationPid() )
                                                      .arg( m_version ) );
  QDir().mkpath( work_dir );
  if( !QFileInfo( work_dir ).isDir() )
  {
    giveUp( "cannot create the temporary work directory" );
    return;
  }
  m_workDir = work_dir;
  m_archivePath = QDir( m_workDir ).absoluteFilePath( "package.tar.gz" );

  mp_file = new QFile( m_archivePath, this );
  if( !mp_file->open( QIODevice::WriteOnly ) )
  {
    giveUp( "cannot write to the temporary work directory" );
    return;
  }

  if( !mp_manager )
    mp_manager = new QNetworkAccessManager( this );

  QUrl download_url( m_downloadUrl );
  QNetworkRequest request( download_url );
  request.setRawHeader( "User-Agent", "ENum-BeeBEEP-Updater" );
  // Release 的下载地址一定会 302 到 objects.githubusercontent.com，不跟重定向拿不到东西
#if QT_VERSION >= QT_VERSION_CHECK(5,9,0)
  request.setAttribute( QNetworkRequest::RedirectPolicyAttribute,
                        QNetworkRequest::NoLessSafeRedirectPolicy );
#elif QT_VERSION >= QT_VERSION_CHECK(5,6,0)
  request.setAttribute( QNetworkRequest::FollowRedirectsAttribute, true );
#endif

  mp_reply = mp_manager->get( request );
  if( !mp_reply )
  {
    giveUp( "network manager refused the request" );
    return;
  }

  connect( mp_reply, SIGNAL( readyRead() ), this, SLOT( onReadyRead() ) );
  connect( mp_reply, SIGNAL( finished() ), this, SLOT( onReplyFinished() ) );

  // QNetworkReply 自己没有超时。这里用的是"卡住"超时而不是总时限：
  // 每收到一段数据就重新计时，所以网速慢只是慢，不会被误杀；真的断了才收手。
  QTimer* stall_timer = new QTimer( mp_reply );
  stall_timer->setObjectName( "stallTimer" );
  stall_timer->setSingleShot( true );
  connect( stall_timer, SIGNAL( timeout() ), this, SLOT( onStalled() ) );
  stall_timer->start( STALL_TIMEOUT_MS );

  qDebug() << "Downloading the new ENum version" << qPrintable( m_version ) << "in background";
}

void ForkSelfUpdate::onReadyRead()
{
  if( !mp_reply || !mp_file )
    return;

  QTimer* stall_timer = mp_reply->findChild<QTimer*>( "stallTimer" );
  if( stall_timer )
    stall_timer->start( STALL_TIMEOUT_MS );

  QByteArray chunk = mp_reply->readAll();
  if( mp_file->size() + chunk.size() > MAX_DOWNLOAD_BYTES )
  {
    mp_reply->abort();
    giveUp( "the downloaded file is unexpectedly large" );
    return;
  }
  if( mp_file->write( chunk ) != chunk.size() )
  {
    mp_reply->abort();
    giveUp( "cannot write the downloaded data (disk full?)" );
  }
}

void ForkSelfUpdate::onStalled()
{
  if( mp_reply )
    mp_reply->abort();   // 会触发 finished()，错误处理在那里统一收口
}

void ForkSelfUpdate::onReplyFinished()
{
  if( m_finished )
    return;

  if( !mp_reply )
  {
    giveUp( "reply disappeared" );
    return;
  }

  QNetworkReply::NetworkError net_error = mp_reply->error();
  QString error_string = mp_reply->errorString();
  mp_reply->deleteLater();
  mp_reply = Q_NULLPTR;

  if( mp_file )
  {
    mp_file->close();
    delete mp_file;
    mp_file = Q_NULLPTR;
  }

  if( net_error != QNetworkReply::NoError )
  {
    // 没网 / 超时 / 限流 / 404：这次没下成而已，安静收场，下次启动再说。
    giveUp( QString( "download failed: %1" ).arg( error_string ) );
    return;
  }

  if( !extractAndStage() )
    return;    // extractAndStage 内部已经调过 giveUp

  qDebug() << "New ENum version" << qPrintable( m_version )
           << "is ready and will be installed when this program exits";
  m_finished = true;
  QDir( m_workDir ).removeRecursively();
  emit downloadFinished();
}

bool ForkSelfUpdate::extractAndStage()
{
  if( !QFileInfo( m_archivePath ).exists() )
  {
    giveUp( "the downloaded archive is missing" );
    return false;
  }

  // 用系统的 tar 解包。这一步同时也是**完整性校验**：包被截断、下到的是一页
  // HTML 错误页、gzip 校验和对不上——tar 都会以非 0 退出，我们就当这次没下到。
  QString extract_dir = QDir( m_workDir ).absoluteFilePath( "x" );
  QDir().mkpath( extract_dir );

  QProcess tar;
  tar.setWorkingDirectory( extract_dir );
  // 发布包是平铺的（beebeep 就在顶层），所以先只解这一个成员；万一以后包的
  // 结构变了（带一层目录），下面再退回整包解开然后找。
  tar.start( "tar", QStringList() << "-xzf" << m_archivePath << "-C" << extract_dir << "beebeep" );
  if( !tar.waitForStarted( 10000 ) )
  {
    giveUp( "tar is not available on this system" );
    return false;
  }
  if( !tar.waitForFinished( 180000 ) )
  {
    tar.kill();
    tar.waitForFinished( 5000 );
    giveUp( "tar did not finish in time" );
    return false;
  }

  QString new_binary = QDir( extract_dir ).absoluteFilePath( "beebeep" );
  if( tar.exitCode() != 0 || !QFileInfo( new_binary ).exists() )
  {
    QProcess tar_all;
    tar_all.setWorkingDirectory( extract_dir );
    tar_all.start( "tar", QStringList() << "-xzf" << m_archivePath << "-C" << extract_dir );
    if( !tar_all.waitForStarted( 10000 ) || !tar_all.waitForFinished( 180000 ) )
    {
      tar_all.kill();
      tar_all.waitForFinished( 5000 );
      giveUp( "cannot extract the downloaded archive" );
      return false;
    }
    if( tar_all.exitCode() != 0 )
    {
      giveUp( "the downloaded archive is damaged" );
      return false;
    }
    new_binary = "";
    QDirIterator it( extract_dir, QStringList() << "beebeep", QDir::Files, QDirIterator::Subdirectories );
    while( it.hasNext() )
    {
      new_binary = it.next();
      break;
    }
    if( new_binary.isEmpty() )
    {
      giveUp( "the archive does not contain a beebeep binary" );
      return false;
    }
  }

  if( !looksLikeElfBinary( new_binary ) )
  {
    giveUp( "the extracted file does not look like a program" );
    return false;
  }

  // 挪进安装目录当暂存文件。跨分区（/tmp 到 /opt）rename 会失败，所以用 copy。
  QString staged_path = stagedFilePathFor( m_version );
  QFile::remove( staged_path );
  if( !QFile::copy( new_binary, staged_path ) )
  {
    giveUp( "cannot place the new version into the install directory" );
    return false;
  }
  if( !looksLikeElfBinary( staged_path ) )
  {
    QFile::remove( staged_path );
    giveUp( "the staged copy is incomplete" );
    return false;
  }
  QFile::setPermissions( staged_path,
                         QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner |
                         QFile::ReadGroup | QFile::ExeGroup |
                         QFile::ReadOther | QFile::ExeOther );

  QMutexLocker locker( &g_staged_mutex );
  g_staged_path = staged_path;
  g_staged_version = m_version;
  return true;
}

void ForkSelfUpdate::giveUp( const QString& reason )
{
  if( m_finished )
    return;
  m_finished = true;

  // 安静收场：只写日志。查更新失败也好、下载失败也好，都不该让聊天软件
  // 弹任何东西出来打扰用户。
  qDebug() << "Background update skipped:" << qPrintable( reason );

  if( mp_reply )
  {
    mp_reply->deleteLater();
    mp_reply = Q_NULLPTR;
  }
  if( mp_file )
  {
    mp_file->close();
    delete mp_file;
    mp_file = Q_NULLPTR;
  }
  if( !m_workDir.isEmpty() )
    QDir( m_workDir ).removeRecursively();

  emit downloadFinished();
}

void ForkSelfUpdate::applyStagedUpdate()
{
  QString staged_path;
  QString staged_version;
  {
    QMutexLocker locker( &g_staged_mutex );
    staged_path = g_staged_path;
    staged_version = g_staged_version;
    g_staged_path.clear();
    g_staged_version.clear();
  }

  if( staged_path.isEmpty() )
    return;      // 绝大多数次退出都走这里：什么都没下过，立刻返回

  QString target_path = QCoreApplication::applicationFilePath();
  QString current_version = QString::fromLatin1( BEEBEEP_FORK_VERSION );

  // 走到这里再验一遍：暂存文件可能在这段时间里被谁删了、或者磁盘出了问题。
  // 宁可不更新，也不能把一个坏文件装成用户的程序。
  if( !looksLikeElfBinary( staged_path ) )
  {
    qWarning() << "Update on exit skipped: the staged file is not usable";
    QFile::remove( staged_path );
    return;
  }
  if( !ForkUpdater::isNewerThanCurrent( staged_version ) )
  {
    qDebug() << "Update on exit skipped: staged version is not newer";
    QFile::remove( staged_path );
    return;
  }

  // 备份被换掉的那个二进制。配置(beebeep.ini)、聊天记录、beebeep.dat 一概不碰。
  QString backup_path = target_path + QString( ".bak.auto-" ) + current_version;
  QFile::remove( backup_path );
  if( !QFile::rename( target_path, backup_path ) )
  {
    // 目录不可写（比如装在 /opt 而当前是普通用户）。**就此收手，绝不提权**——
    // 用户下次自己 sudo 跑一次 install.sh 就升上去了。
    qWarning() << "Update on exit skipped: cannot replace" << qPrintable( target_path )
               << "(install directory is not writable)";
    QFile::remove( staged_path );
    return;
  }

  if( !QFile::rename( staged_path, target_path ) )
  {
    // 同目录 rename 走到这一步几乎不可能失败，但万一失败了，用户的程序就没了——
    // 所以立刻把备份改回去，宁可留在旧版本。
    qWarning() << "Update on exit failed: rolling back to the previous binary";
    QFile::rename( backup_path, target_path );
    QFile::remove( staged_path );
    return;
  }

  QFile::setPermissions( target_path,
                         QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner |
                         QFile::ReadGroup | QFile::ExeGroup |
                         QFile::ReadOther | QFile::ExeOther );

  qDebug() << "Updated to version" << qPrintable( staged_version )
           << "on exit (previous binary kept as" << qPrintable( QFileInfo( backup_path ).fileName() ) << ")";
}
