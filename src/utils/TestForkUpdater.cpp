//////////////////////////////////////////////////////////////////////
//
// Fork addition (ENum): standalone unit test for ForkUpdater version
// comparison. NOT part of the beebeep binary (not listed in utils.pri).
//
// 版本比较错一次，用户要么永远收不到更新提示，要么被永远提示"有新版"。
// 这块逻辑纯粹是字符串算术，不需要网络也不需要界面，所以单独拎出来测。
//
// Build & run:
//   cd src && g++ -fPIC -I. -Icore -Iutils $(pkg-config --cflags Qt5Core) \
//       utils/TestForkUpdater.cpp utils/ForkUpdater.cpp \
//       $(pkg-config --libs Qt5Core) $(pkg-config --libs Qt5Network) \
//       -o /tmp/test_forkupdater && /tmp/test_forkupdater
//
//////////////////////////////////////////////////////////////////////

#include "ForkUpdater.h"
#include "Version.h"
#include <QCoreApplication>
#include <QDebug>
#include <cstdio>

static int g_failures = 0;
static int g_checks = 0;

static void expectCmp( const QString& a, const QString& b, int expected, const char* why )
{
  g_checks++;
  int got = ForkUpdater::compareVersions( a, b );
  if( got != expected )
  {
    g_failures++;
    printf( "  FAIL: compare(\"%s\", \"%s\") = %d, expected %d  [%s]\n",
            qPrintable( a ), qPrintable( b ), got, expected, why );
  }
}

static void expectNewer( const QString& v, bool expected, const char* why )
{
  g_checks++;
  bool got = ForkUpdater::isNewerThanCurrent( v );
  if( got != expected )
  {
    g_failures++;
    printf( "  FAIL: isNewerThanCurrent(\"%s\") = %s, expected %s  [%s]\n",
            qPrintable( v ), got ? "true" : "false",
            expected ? "true" : "false", why );
  }
}

int main( int argc, char** argv )
{
  QCoreApplication app( argc, argv );

  printf( "ForkUpdater version-comparison tests (current fork version = %s)\n",
          BEEBEEP_FORK_VERSION );

  // 数字段按数值比，不是按字符串——1.10 > 1.9 是最经典的坑
  expectCmp( "1.10", "1.9", 1, "1.10 must be newer than 1.9" );
  expectCmp( "1.9", "1.10", -1, "1.9 must be older than 1.10" );
  expectCmp( "1.10.0", "1.9.9", 1, "numeric compare across segments" );
  expectCmp( "2.0", "1.99", 1, "major beats minor" );

  // v 前缀不影响比较（GitHub 的 tag 带 v，代码里的常量不带）
  expectCmp( "v1.1", "1.1", 0, "v prefix is ignored" );
  expectCmp( "V1.2", "1.1", 1, "uppercase V prefix is ignored" );
  expectCmp( "v1.1.0", "v1.1.0", 0, "identical tags are equal" );

  // 位数不齐补 0
  expectCmp( "1.1", "1.1.0", 0, "missing segments are zero-padded" );
  expectCmp( "1.1.1", "1.1", 1, "extra non-zero segment wins" );
  expectCmp( "1", "1.0.0", 0, "single segment equals padded" );

  // 预发布版比同号正式版小
  expectCmp( "1.2.0", "1.2.0-beta", 1, "release beats prerelease" );
  expectCmp( "1.2.0-beta", "1.2.0", -1, "prerelease loses to release" );
  expectCmp( "1.2.0-rc2", "1.2.0-rc1", 1, "prerelease ordering" );

  // 垃圾输入退化成最小版本，而不是崩掉或误报升级
  expectCmp( "", "1.1", -1, "empty string is the smallest" );
  expectCmp( "latest", "1.1", -1, "non-numeric is the smallest" );
  expectCmp( "", "", 0, "two empty strings are equal" );

  // isNewerThanCurrent 对着真实的 BEEBEEP_FORK_VERSION 跑
  expectNewer( QString::fromLatin1( BEEBEEP_FORK_VERSION ), false,
               "the current version is not newer than itself" );
  expectNewer( "v" + QString::fromLatin1( BEEBEEP_FORK_VERSION ), false,
               "same version with a v prefix is not an update" );
  expectNewer( "999.0", true, "a much higher version is an update" );
  expectNewer( "0.1", false, "an older version is not an update" );
  // 空 tag（GitHub 返回异常时会出现）绝不能被当成"有更新"
  expectNewer( "", false, "an empty tag is never an update" );
  expectNewer( "   ", false, "a blank tag is never an update" );

  printf( "\n%d checks, %d failures\n", g_checks, g_failures );
  if( g_failures == 0 )
    printf( "ALL TESTS PASSED\n" );
  return g_failures == 0 ? 0 : 1;
}
