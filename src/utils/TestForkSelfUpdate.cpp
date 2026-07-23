//////////////////////////////////////////////////////////////////////
//
// Fork addition (ENum): standalone test for the exit-time self-update.
// NOT part of the beebeep binary (not listed in utils.pri).
//
// 这块代码会**替换用户的可执行文件**，是整个 fork 里出错代价最高的一段，
// 所以单独拎出来测，而且是端到端地测：
//   - 测试进程自己扮演"已安装的 BeeBEEP"（从一个临时安装目录里跑起来），
//   - 一个只监听 127.0.0.1 的小 HTTP 服务器扮演 GitHub Release，
//   - 真下载、真解 tar、真替换、真备份，最后逐条核对结果。
// 全程只走 loopback，可以（也应该）在 `unshare -n` 里跑——这样能证明它
// 一个外部连接都没发起。
//
// Build & run:
//   cd src && moc utils/ForkSelfUpdate.h -o /tmp/moc_ForkSelfUpdate.cpp && \
//     g++ -fPIC -I. -Icore -Iutils $(pkg-config --cflags Qt5Core Qt5Network) \
//       utils/TestForkSelfUpdate.cpp utils/ForkSelfUpdate.cpp utils/ForkUpdater.cpp \
//       /tmp/moc_ForkSelfUpdate.cpp \
//       $(pkg-config --libs Qt5Core Qt5Network) -o <installdir>/beebeep && \
//     <installdir>/beebeep
//
//////////////////////////////////////////////////////////////////////

#include "ForkSelfUpdate.h"
#include "Version.h"
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDebug>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>
#include <cstdio>

static int g_failures = 0;
static int g_checks = 0;

static void check( bool ok, const char* what )
{
  g_checks++;
  if( ok )
  {
    printf( "  ok    %s\n", what );
  }
  else
  {
    printf( "  FAIL  %s\n", what );
    g_failures++;
  }
}

static QByteArray fileHash( const QString& path )
{
  QFile f( path );
  if( !f.open( QIODevice::ReadOnly ) )
    return QByteArray();
  QCryptographicHash h( QCryptographicHash::Sha256 );
  h.addData( &f );
  return h.result().toHex();
}

// 一个只服务一次请求的极简 HTTP 服务器，绑在 127.0.0.1 的随机端口上。
class OneShotServer
{
public:
  OneShotServer( const QByteArray& body, int status_code = 200 )
    : m_body( body ), m_status( status_code )
  {
    m_server.listen( QHostAddress::LocalHost, 0 );
    QObject::connect( &m_server, &QTcpServer::newConnection, [this]()
    {
      QTcpSocket* sock = m_server.nextPendingConnection();
      QObject::connect( sock, &QTcpSocket::readyRead, [this, sock]()
      {
        sock->readAll();
        QByteArray head = QString( "HTTP/1.1 %1 %2\r\nContent-Length: %3\r\nConnection: close\r\n\r\n" )
                            .arg( m_status ).arg( m_status == 200 ? "OK" : "Not Found" )
                            .arg( m_body.size() ).toLatin1();
        sock->write( head );
        sock->write( m_body );
        sock->flush();
        sock->disconnectFromHost();
      } );
    } );
  }

  QString url() const { return QString( "http://127.0.0.1:%1/beebeep-v99.0-linux-x86_64.tar.gz" ).arg( m_server.serverPort() ); }

private:
  QTcpServer m_server;
  QByteArray m_body;
  int m_status;
};

// 跑一次完整的下载流程，返回是否成功暂存
static bool runDownload( const QString& url, const QString& version )
{
  ForkSelfUpdate updater;
  updater.setDownload( url, version );
  QEventLoop loop;
  QObject::connect( &updater, &ForkSelfUpdate::downloadFinished, &loop, &QEventLoop::quit );
  QTimer::singleShot( 0, &updater, SLOT( startDownload() ) );
  QTimer::singleShot( 60000, &loop, SLOT( quit() ) );   // 防止测试自己挂死
  loop.exec();
  return ForkSelfUpdate::hasStagedUpdate();
}

// 造一个假的发布包：里面的 "beebeep" 是一个真的 ELF 可执行文件（拿 /bin/bash 冒充）
static QByteArray buildFakePackage( const QString& work_dir, const QString& source_binary )
{
  QDir().mkpath( work_dir );
  QFile::remove( work_dir + "/beebeep" );
  QFile::copy( source_binary, work_dir + "/beebeep" );
  QProcess tar;
  tar.setWorkingDirectory( work_dir );
  tar.start( "tar", QStringList() << "-czf" << "pkg.tar.gz" << "beebeep" );
  tar.waitForFinished( 60000 );
  QFile f( work_dir + "/pkg.tar.gz" );
  f.open( QIODevice::ReadOnly );
  return f.readAll();
}

int main( int argc, char** argv )
{
  QCoreApplication app( argc, argv );

  QString install_dir = QCoreApplication::applicationDirPath();
  QString self_path = QCoreApplication::applicationFilePath();

  // 只报告"安装目录能不能写"就退出。用来从一个只读目录（模拟装在 /opt、
  // 目录属于 root 的情况）里跑一次，验证那种情况下我们确实会放弃。
  if( argc > 1 && QString::fromLatin1( argv[ 1 ] ) == QString( "--writable-check-only" ) )
  {
    bool writable = ForkSelfUpdate::installDirectoryIsWritable();
    printf( "install dir %s is %s\n", qPrintable( install_dir ), writable ? "WRITABLE" : "NOT-WRITABLE" );
    return writable ? 0 : 2;
  }
  QString work_dir = QDir::temp().absoluteFilePath( "fsu-test-work" );

  printf( "ForkSelfUpdate end-to-end test\n" );
  printf( "  install dir : %s\n", qPrintable( install_dir ) );
  printf( "  fork version: %s\n\n", BEEBEEP_FORK_VERSION );

  QByteArray original_hash = fileHash( self_path );

  // 用户的配置/数据文件：整个过程一个字节都不许动
  QFile ini( install_dir + "/beebeep.ini" );
  ini.open( QIODevice::WriteOnly ); ini.write( "[Gui]\nForkAutoCheckUpdates=true\n" ); ini.close();
  QFile dat( install_dir + "/beebeep.dat" );
  dat.open( QIODevice::WriteOnly ); dat.write( "chat history must survive" ); dat.close();
  QByteArray ini_hash = fileHash( install_dir + "/beebeep.ini" );
  QByteArray dat_hash = fileHash( install_dir + "/beebeep.dat" );

  printf( "[1] 环境自检 / preconditions\n" );
  check( ForkSelfUpdate::isSupportedPlatform(), "Linux is a supported platform" );
  check( ForkSelfUpdate::installDirectoryIsWritable(), "install dir reports writable" );
  check( !ForkSelfUpdate::hasStagedUpdate(), "nothing staged at startup" );

  printf( "\n[2] 什么都没下过时，退出钩子必须是空操作 / apply is a no-op when nothing staged\n" );
  ForkSelfUpdate::applyStagedUpdate();
  check( fileHash( self_path ) == original_hash, "binary untouched" );
  check( !QFileInfo( self_path + ".bak.auto-" + QString( BEEBEEP_FORK_VERSION ) ).exists(), "no backup created" );

  printf( "\n[3] 失败必须安静收场，且不留暂存文件 / failures stage nothing\n" );
  {
    OneShotServer not_found( "", 404 );
    check( !runDownload( not_found.url(), "99.0" ), "404 -> nothing staged" );
  }
  {
    OneShotServer html( "<html><body>rate limited</body></html>" );
    check( !runDownload( html.url(), "99.0" ), "HTML error page -> nothing staged" );
  }
  {
    QByteArray good = buildFakePackage( work_dir, "/bin/bash" );
    OneShotServer truncated( good.left( good.size() / 3 ) );
    check( !runDownload( truncated.url(), "99.0" ), "truncated archive -> nothing staged" );
  }
  {
    OneShotServer garbage( QByteArray( 2 * 1024 * 1024, 'x' ) );
    check( !runDownload( garbage.url(), "99.0" ), "garbage payload -> nothing staged" );
  }
  check( QDir( install_dir ).entryList( QStringList() << ".beebeep-update-*", QDir::Files | QDir::Hidden ).isEmpty(),
         "no leftover staging files after failures" );
  check( fileHash( self_path ) == original_hash, "binary still untouched after failures" );

  printf( "\n[4] 下载成功只暂存，绝不当场替换 / success stages but does not swap yet\n" );
  QByteArray package = buildFakePackage( work_dir, "/bin/bash" );
  QByteArray new_binary_hash = fileHash( work_dir + "/beebeep" );
  {
    OneShotServer server( package );
    check( runDownload( server.url(), "99.0" ), "download + extract + verify succeeded" );
  }
  check( ForkSelfUpdate::stagedVersion() == QString( "99.0" ), "staged version recorded" );
  check( fileHash( self_path ) == original_hash, "running binary NOT replaced while running" );
  QStringList staged_files = QDir( install_dir ).entryList( QStringList() << ".beebeep-update-*", QDir::Files | QDir::Hidden );
  check( staged_files.size() == 1, "exactly one staged file in the install dir" );
  if( !staged_files.isEmpty() )
    check( fileHash( install_dir + "/" + staged_files.first() ) == new_binary_hash, "staged file is the new binary" );

  printf( "\n[5] 退出那一刻替换 + 备份 / the swap happens at exit\n" );
  ForkSelfUpdate::applyStagedUpdate();
  QString backup_path = self_path + ".bak.auto-" + QString( BEEBEEP_FORK_VERSION );
  check( fileHash( self_path ) == new_binary_hash, "installed binary is now the new version" );
  check( QFileInfo( backup_path ).exists(), "previous binary backed up as beebeep.bak.auto-<version>" );
  check( fileHash( backup_path ) == original_hash, "backup is byte-identical to the old binary" );
  check( QFileInfo( self_path ).isExecutable(), "new binary is executable" );
  check( !ForkSelfUpdate::hasStagedUpdate(), "staged state cleared after applying" );
  check( QDir( install_dir ).entryList( QStringList() << ".beebeep-update-*", QDir::Files | QDir::Hidden ).isEmpty(),
         "no staging file left behind" );

  printf( "\n[6] 用户数据一个字节都没动 / user data untouched\n" );
  check( fileHash( install_dir + "/beebeep.ini" ) == ini_hash, "beebeep.ini unchanged" );
  check( fileHash( install_dir + "/beebeep.dat" ) == dat_hash, "beebeep.dat unchanged" );

  printf( "\n[7] 版本不比当前新就不装 / never downgrade\n" );
  {
    OneShotServer server( package );
    check( runDownload( server.url(), "0.1" ), "an old version can still be staged by an explicit call" );
  }
  QByteArray before_downgrade = fileHash( self_path );
  ForkSelfUpdate::applyStagedUpdate();
  check( fileHash( self_path ) == before_downgrade, "apply refused to install the older version" );
  check( QDir( install_dir ).entryList( QStringList() << ".beebeep-update-*", QDir::Files | QDir::Hidden ).isEmpty(),
         "the refused staging file was cleaned up" );

  printf( "\n[8] 崩溃残留的暂存文件会被清掉 / stale staging files are removed at startup\n" );
  {
    QFile leftover( install_dir + "/.beebeep-update-42.0" );
    leftover.open( QIODevice::WriteOnly ); leftover.write( "junk" ); leftover.close();
    ForkSelfUpdate::removeStaleStagedFiles();
    check( !QFileInfo( install_dir + "/.beebeep-update-42.0" ).exists(), "leftover file removed" );
  }

  QDir( work_dir ).removeRecursively();

  printf( "\n%d checks, %d failures\n", g_checks, g_failures );
  return g_failures == 0 ? 0 : 1;
}
