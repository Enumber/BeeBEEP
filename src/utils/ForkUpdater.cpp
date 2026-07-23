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

#include "ForkUpdater.h"
#include "Version.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QRegularExpression>
#include <QTimer>


ForkUpdater::ForkUpdater( QObject* parent )
  : QObject( parent ), mp_manager( Q_NULLPTR ), m_versionAvailable( "" ),
    m_releaseUrl( "" ), m_downloadUrl( "" ), m_hasError( false )
{
}

int ForkUpdater::compareVersions( const QString& a, const QString& b )
{
  // "v1.2.3" / "1.2.3-beta" -> 数字段 + 预发布段
  auto split_version = []( const QString& raw, QList<int>* numbers, QString* pre )
  {
    QString s = raw.trimmed();
    if( s.startsWith( 'v', Qt::CaseInsensitive ) )
      s = s.mid( 1 );
    // +build 元数据按 semver 不参与比较
    int plus_pos = s.indexOf( '+' );
    if( plus_pos >= 0 )
      s = s.left( plus_pos );
    int dash_pos = s.indexOf( '-' );
    QString core = dash_pos >= 0 ? s.left( dash_pos ) : s;
    *pre = dash_pos >= 0 ? s.mid( dash_pos + 1 ) : QString();
    // 只认数字段：拆不出数字的（空串、"latest"）当成 0，永远比真实版本号小,
    // 于是"解析失败"的后果是"认为没有新版本"，而不是误报升级。
    QRegularExpression re( "(\\d+)" );
    QRegularExpressionMatchIterator it = re.globalMatch( core );
    while( it.hasNext() )
      numbers->append( it.next().captured( 1 ).toInt() );
    if( numbers->isEmpty() )
      numbers->append( 0 );
  };

  QList<int> na, nb;
  QString pa, pb;
  split_version( a, &na, &pa );
  split_version( b, &nb, &pb );

  // 位数不齐补 0：1.2 == 1.2.0
  int width = qMax( na.size(), nb.size() );
  while( na.size() < width ) na.append( 0 );
  while( nb.size() < width ) nb.append( 0 );

  for( int i = 0; i < width; i++ )
  {
    if( na.at( i ) != nb.at( i ) )
      return na.at( i ) < nb.at( i ) ? -1 : 1;
  }

  // 数字段一样，比预发布段：没有后缀的是正式版，大于任何预发布版
  if( pa.isEmpty() && pb.isEmpty() )
    return 0;
  if( pa.isEmpty() )
    return 1;                 // 1.2.0 > 1.2.0-beta
  if( pb.isEmpty() )
    return -1;
  if( pa == pb )
    return 0;
  return pa < pb ? -1 : 1;
}

bool ForkUpdater::isNewerThanCurrent( const QString& version_to_check )
{
  if( version_to_check.trimmed().isEmpty() )
    return false;
  return compareVersions( version_to_check, QString::fromLatin1( BEEBEEP_FORK_VERSION ) ) > 0;
}

void ForkUpdater::checkForUpdate()
{
  if( !mp_manager )
  {
    mp_manager = new QNetworkAccessManager( this );
    connect( mp_manager, SIGNAL( finished( QNetworkReply* ) ), this, SLOT( onReplyFinished( QNetworkReply* ) ) );
  }

  QNetworkRequest request( QUrl( QString::fromLatin1( BEEBEEP_FORK_API_LATEST ) ) );
  // GitHub 不带 User-Agent 直接 403
  request.setRawHeader( "User-Agent", "ENum-BeeBEEP-Updater" );
  request.setRawHeader( "Accept", "application/vnd.github+json" );
  // GitHub 的 API 会 302 到 CDN，不跟重定向就永远拿不到内容
#if QT_VERSION >= QT_VERSION_CHECK(5,9,0)
  request.setAttribute( QNetworkRequest::RedirectPolicyAttribute,
                        QNetworkRequest::NoLessSafeRedirectPolicy );
#elif QT_VERSION >= QT_VERSION_CHECK(5,6,0)
  request.setAttribute( QNetworkRequest::FollowRedirectsAttribute, true );
#endif

  QNetworkReply* reply = mp_manager->get( request );
  if( !reply )
  {
    m_hasError = true;
    emit checkFinished();
    return;
  }

  // QNetworkReply 自己没有超时（Qt 5.15 才有 setTransferTimeout）。没有这个兜底,
  // 连到一个不回包的网络时这个对象会一直挂着不放。
  QTimer* timeout = new QTimer( reply );
  timeout->setSingleShot( true );
  connect( timeout, SIGNAL( timeout() ), reply, SLOT( abort() ) );
  timeout->start( 10000 );
}

void ForkUpdater::onReplyFinished( QNetworkReply* reply )
{
  if( !reply )
  {
    m_hasError = true;
    emit checkFinished();
    return;
  }

  if( reply->error() != QNetworkReply::NoError )
  {
    // 没网 / 超时 / 403 限流 / 404 还没发过 Release：都只是"这次没查到"。
    // 只写 debug 日志，绝不打扰用户——聊天软件不该因为查不到更新弹框。
    qDebug() << "Fork update check failed:" << qPrintable( reply->errorString() );
    m_hasError = true;
    reply->deleteLater();
    emit checkFinished();
    return;
  }

  QByteArray payload = reply->readAll();
  reply->deleteLater();
  parseRelease( payload );

  if( !m_versionAvailable.isEmpty() && isNewerThanCurrent( m_versionAvailable ) )
    emit updateAvailable( m_versionAvailable, m_releaseUrl );

  emit checkFinished();
}

void ForkUpdater::parseRelease( const QByteArray& payload )
{
  QJsonParseError parse_error;
  QJsonDocument doc = QJsonDocument::fromJson( payload, &parse_error );
  // 返回的可能是代理插的一页 HTML，也可能是被截断的 JSON。解析不了就当没查到。
  if( parse_error.error != QJsonParseError::NoError || !doc.isObject() )
  {
    qDebug() << "Fork update check: unexpected reply from GitHub";
    m_hasError = true;
    return;
  }

  QJsonObject root = doc.object();
  QString tag = root.value( "tag_name" ).toString();
  if( tag.trimmed().isEmpty() )
    tag = root.value( "name" ).toString();
  if( tag.trimmed().isEmpty() )
  {
    m_hasError = true;
    return;
  }

  m_versionAvailable = tag.trimmed();
  if( m_versionAvailable.startsWith( 'v', Qt::CaseInsensitive ) )
    m_versionAvailable = m_versionAvailable.mid( 1 );
  m_releaseUrl = root.value( "html_url" ).toString();
  if( m_releaseUrl.isEmpty() )
    m_releaseUrl = QString::fromLatin1( BEEBEEP_FORK_URL );

  // 从 assets 里挑 Linux 二进制包（名字里带 linux-x86_64 的那个）
  QJsonArray assets = root.value( "assets" ).toArray();
  QString hint = QString::fromLatin1( BEEBEEP_FORK_ASSET_HINT );
  for( int i = 0; i < assets.size(); i++ )
  {
    QJsonObject asset = assets.at( i ).toObject();
    QString name = asset.value( "name" ).toString();
    QString url = asset.value( "browser_download_url" ).toString();
    if( name.contains( hint, Qt::CaseInsensitive ) && !url.isEmpty() )
    {
      m_downloadUrl = url;
      break;
    }
  }
}
