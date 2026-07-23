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

#include "Avatar.h"
#include "GuiChatItem.h"
#include "GuiUserItem.h"
#include "IconManager.h"
#include "PluginManager.h"
#include "Settings.h"
#include "UserManager.h"

#include <QPainter>

// WeChat-style unread badge: a red circle with the count, drawn over the top-right corner
// of the avatar itself instead of a "(3) " text prefix in front of the contact's name.
static QIcon addUnreadBadge( const QIcon& base_icon, int unread_messages, int icon_size )
{
  if( unread_messages <= 0 )
    return base_icon;

  QPixmap pm = base_icon.pixmap( icon_size, icon_size );
  if( pm.isNull() )
    return base_icon;

  QPixmap badged_pm = pm.copy();
  QPainter painter( &badged_pm );
  painter.setRenderHint( QPainter::Antialiasing, true );

  QString count_text = unread_messages > 99 ? QString( "99+" ) : QString::number( unread_messages );

  QFont badge_font = painter.font();
  badge_font.setPixelSize( qMax( 8, icon_size / 3 ) );
  badge_font.setBold( true );
  painter.setFont( badge_font );

  QFontMetrics fm( badge_font );
  int text_width = fm.horizontalAdvance( count_text );
  int badge_h = fm.height() + 2;
  int badge_w = qMax( badge_h, text_width + 6 );

  QRectF badge_rect( badged_pm.width() - badge_w - 1, 1, badge_w, badge_h );

  painter.setPen( Qt::NoPen );
  painter.setBrush( QColor( "#FA5151" ) );
  painter.drawRoundedRect( badge_rect, badge_h / 2.0, badge_h / 2.0 );

  painter.setPen( Qt::white );
  painter.drawText( badge_rect, Qt::AlignCenter, count_text );

  painter.end();
  return QIcon( badged_pm );
}


QString GuiUserItem::othersWorkgroup()
{
  return QObject::tr( "others" );
}

GuiUserItem::GuiUserItem( QTreeWidget* parent )
  : QTreeWidgetItem( parent ), m_parentWorkgroup( "" )
{
  setData( 0, Workgroup, false );
}

GuiUserItem::GuiUserItem( QTreeWidgetItem* parent )
  : QTreeWidgetItem( parent ), m_parentWorkgroup( "" )
{
  setData( 0, Workgroup, false );
}

void GuiUserItem::setWorkgroup( const QString& wg_name )
{
  setData( 0, Workgroup, true );
  setData( 0, UserName, wg_name );
  setText( 0, wg_name );
}

static int UserStatusSortingOrder( int user_status )
{
  switch( user_status )
  {
  case User::Offline : return 4;
  case User::Busy    : return 3;
  case User::Away    : return 2;
  default:
    return 1;
  }
}

bool GuiUserItem::operator<( const QTreeWidgetItem& item ) const
{
  QString user_name = data( 0, GuiUserItem::UserName ).toString().toLower();
  QString other_name = item.data( 0, GuiUserItem::UserName ).toString().toLower();
  int user_item_priority = data( 0, GuiUserItem::Priority ).toInt();
  int other_priority = item.data( 0, GuiUserItem::Priority ).toInt();

  bool user_workgroup = data( 0, GuiUserItem::Workgroup ).toBool();
  bool other_workgroup = item.data( 0, GuiUserItem::Workgroup ).toBool();
  if( user_workgroup || other_workgroup )
  {
    if( user_workgroup && !other_workgroup )
    {
      return true;
    }
    else if( !user_workgroup && other_workgroup )
    {
      return false;
    }
    else
    {
      if( user_name == GuiUserItem::othersWorkgroup() )
        return false;
      else if( other_name == GuiUserItem::othersWorkgroup() )
        return true;
      else
        return user_name < other_name;
    }
  }

  if( Settings::instance().userSortingMode() == 1 ) // by name
  {
    return user_name < other_name;
  }
  else if( Settings::instance().userSortingMode() == 2 ) // by status
  {
    int user_status = UserStatusSortingOrder( data( 0, GuiUserItem::Status ).toInt() );
    int other_status = UserStatusSortingOrder( item.data( 0, GuiUserItem::Status ).toInt() );

    if( user_status != other_status )
      return user_status < other_status;
    else
      return user_name < other_name;
  }
  else if( Settings::instance().userSortingMode() == 3 ) // by messages
  {
    int user_messages = unreadMessages();
    int other_messages = item.data( 0, UnreadMessages ).toInt();
    if( user_messages != other_messages )
      return user_messages > other_messages; // reverse order
    else
      return user_item_priority < other_priority;
  }
  else
  {
    if( user_item_priority != other_priority )
      return user_item_priority < other_priority;
    else
      return user_name < other_name;
  }
}

QIcon GuiUserItem::selectUserIcon( int user_status, bool use_big_icon ) const
{
  return use_big_icon ? QIcon( Bee::menuUserStatusIconFileName( user_status ) ) : Bee::userStatusIcon( user_status );
}

bool GuiUserItem::updateUser()
{
  return isWorkgroup() ? false : updateUser( UserManager::instance().findUser( userId() ) );
}

bool GuiUserItem::updateUser( const User& u )
{
  if( isWorkgroup() )
    return false;
  if( u.id() != userId() )
    return false;
  if( !u.isValid() )
  {
    setData( 0, GuiUserItem::Priority, 100000000 );
    return false;
  }

  QString user_name = u.isLocal() ? QString( " %1 " ).arg( GuiChatItem::defaultChatName() ) : Bee::userNameToShow( u, false );
  setData( 0, UserName, user_name );
  setData( 0, Status, u.status() );

  int unread_messages = unreadMessages();

  QString s = user_name.trimmed();

  if( u.isLocal() && !Settings::instance().chatWithAllUsersIsEnabled() )
    s.append( QString( " [%1] " ).arg( QObject::tr( "read only" ) ) );

  int user_priority = 1;

  if( Settings::instance().showUserStatusDescription() && !u.statusDescription().isEmpty() )
    s += QString( "\n[%1]" ).arg( u.statusDescription() );
  else
    s += " ";

  setText( 0, s );

  if( u.isLocal() )
    setIcon( 0, m_defaultIcon );
  else
    setIcon( 0, addUnreadBadge( Bee::avatarForUser( u, Settings::instance().avatarIconSize(), Settings::instance().showUserPhoto() ), unread_messages, Settings::instance().avatarIconSize().width() ) );

  QString tool_tip;
  if( u.isLocal() )
  {
    tool_tip = QObject::tr( "Click to open chat with all local users" );
  }
  else
  {
    tool_tip = Bee::toolTipForUser( u, false );
    tool_tip += QString( "\n<%1>" ).arg( QObject::tr( "Click to send a private message" ) );
    user_priority = u.isFavorite() ? 100 : 10000;
    user_priority += u.isStatusConnected() ? (1000*u.status()) : 10000000;
  }

  user_priority -= (unread_messages > 99 ? 99 : unread_messages);
  user_priority -= qMin( (int)messages(), 899 );
  user_priority = u.isLocal() ? 1 : qMax( 2, user_priority );
  setData( 0, GuiUserItem::Priority, user_priority );
  setToolTip( 0, tool_tip );

  QFont f = font( 0 );
  f.setBold( unread_messages > 0 );
  setFont( 0, f );

  showUserStatus();

  return true;
}

void GuiUserItem::showUserStatus()
{
  int user_status = data( 0, Status ).toInt();

  if( userId() == ID_LOCAL_USER )
    setBackground( 0, Bee::defaultBackgroundBrush() );
  else if( Settings::instance().showUserStatusBackgroundColor() )
    setBackground( 0, Bee::userStatusBackgroundBrush( user_status ) );
  else
    setBackground( 0, Bee::defaultBackgroundBrush() );

  if( userId() == ID_LOCAL_USER && !Settings::instance().chatWithAllUsersIsEnabled() )
    setTextColor( 0, Bee::userStatusColor( User::Offline ) );
  else if( user_status == User::Offline )
    setTextColor( 0, Bee::userStatusColor( user_status ) );
  else if( Settings::instance().useDarkStyle() )
    setTextColor( 0, QColor( "#F0F0F0" ) );
  else
    setTextColor( 0, QColor( Qt::black ) );
}

void GuiUserItem::onTickEvent( int )
{
  // Unread state is now a static badge drawn in updateUser() (see addUnreadBadge()),
  // not a blink between the avatar and a generic message icon -- nothing to do per-tick.
}
