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

#include "BeeUtils.h"
#include "GuiChatMessage.h"
#include "ChatMessage.h"
#include "EmoticonManager.h"
#include "Settings.h"
#include "Protocol.h"
#include "Settings.h"
#include "UserManager.h"


static QString textImportantPrefix()
{
  return QString( "<font color=red><b>!!</b></font> " );
}

static QString textImportantSuffix()
{
  return QString( "" );
}

QString GuiChatMessage::datetimestampToString( const ChatMessage& cm, bool show_timestamp, bool show_datestamp )
{
  QString date_time_stamp_format = "";

  if( show_datestamp || cm.timestamp().date() != QDate::currentDate() )
  {
//: Date format: do not change letters. More info in https://doc.qt.io/qt-5/qdatetime.html#toString
    date_time_stamp_format += QT_TRANSLATE_NOOP( "Date", "yyyy-MM-dd" );
  }

  if( show_timestamp )
  {
    if( !date_time_stamp_format.isEmpty() )
      date_time_stamp_format += QString( " " );
    if( Settings::instance().useMessageTimestampWithAP() )
    {
//: Time format: do not change letters. More info in https://doc.qt.io/qt-5/qdatetime.html#toString
      date_time_stamp_format += QT_TRANSLATE_NOOP( "Date", "h:mm:ss ap" );
    }
    else
    {
//: Time format: do not change letters. More info in https://doc.qt.io/qt-5/qdatetime.html#toString
      date_time_stamp_format += QT_TRANSLATE_NOOP( "Date", "hh:mm:ss" );
    }
  }

  return date_time_stamp_format.isEmpty() ? date_time_stamp_format : (Settings::instance().useMessageTimestampWithAP() ? QLocale("en_US").toString( cm.timestamp(), date_time_stamp_format ) : cm.timestamp().toString( date_time_stamp_format ));
}

// WeChat-style bubbles: green for your own messages; received messages use a white fill
 // plus a light border so they stay visible on the chat pane's #FFFFFF background
 // (without the border they look like plain unstyled text).
 // Always keep bubbles separate (never merged) with a dedicated spacer row — QTextBrowser
 // collapses CSS margins on tables, so margin alone is not enough.
static QString bubbleCellStyle( bool is_own_message )
{
  if( is_own_message )
    return QLatin1String( "background-color:#95EC69;border-radius:12px;" );
  return QLatin1String( "background-color:#F5F5F5;border:1px solid #D9D9D9;border-radius:12px;" );
}

static QString bubbleVerticalSpacerHtml()
{
  // Dedicated spacer table (≥12px). QTextBrowser honors td height better than CSS margin.
  return QLatin1String(
    "<table width=\"100%\" cellspacing=\"0\" cellpadding=\"0\" border=\"0\">"
    "<tr><td height=\"12\" style=\"font-size:1px;line-height:12px;height:12px;\">&nbsp;</td></tr>"
    "</table>" );
}

QString GuiChatMessage::centeredTimestampHtml( const ChatMessage& cm )
{
  QString ts = GuiChatMessage::datetimestampToString( cm, true, cm.timestamp().date() != QDate::currentDate() );
  if( ts.isEmpty() )
    return QString();
  return QString( "<table width=\"100%\" cellspacing=\"0\" cellpadding=\"6\" border=\"0\"><tr>"
                  "<td align=\"center\"><font size=\"-1\" color=\"#999999\">%1</font></td>"
                  "</tr></table>" ).arg( ts );
}

bool GuiChatMessage::shouldShowCenteredTimestamp( const QDateTime& last_ts, const QDateTime& msg_ts )
{
  if( !msg_ts.isValid() )
    return false;
  if( !last_ts.isValid() )
    return true;
  // Merge timestamps for messages sent within a short window (WeChat-like).
  return last_ts.secsTo( msg_ts ) >= 180;
}

QString GuiChatMessage::formatMessage( const User& u, const ChatMessage& cm, VNumber last_user_id, bool show_timestamp, bool show_datestamp,
                                       bool skip_system_message, bool show_message_group_by_user, bool use_your_name, bool use_chat_compact )
{
  QString text_formatted = cm.message();

  if( cm.isSourceCode() )
  {
    text_formatted.replace( QChar( '&' ), QLatin1String( "&amp;" ) );
    text_formatted.replace( QChar( '<' ), QLatin1String( "&lt;" ) );
    text_formatted.replace( QChar( '>' ), QLatin1String( "&gt;" ) );
    text_formatted.prepend( "\n<code>" );
    text_formatted.append( "\n</code>\n" );
  }

  text_formatted.replace( QString( "  " ), QLatin1String( "&nbsp;&nbsp;" ) );
  text_formatted.replace( QChar( '\t' ), QLatin1String( "&nbsp;&nbsp;&nbsp;&nbsp;" ) );
  text_formatted.replace( QChar( '\r' ), QLatin1String( "" ) );
  text_formatted.replace( QChar( '\n' ), QLatin1String( "<br>" ) );

  if( !cm.isSourceCode() )
  {
    QColor text_color = (cm.textColor().isValid() && cm.textColor() != QColor( 0, 0, 0 ) && cm.textColor() != QColor( 255, 255, 255 ) ) ? cm.textColor() : QColor();
    if( text_color.isValid() && Bee::isColorVisibleInChat( text_color ) )
    {
      text_formatted.prepend( QString( "<font color=%1>" ).arg( text_color.name() ) );
      text_formatted.append( QLatin1String( "</font>" ) );
    }
  }

  if( cm.isImportant() )
  {
    text_formatted.prepend( textImportantPrefix() );
    text_formatted.append( textImportantSuffix() );
  }

  Q_UNUSED( show_message_group_by_user );
  Q_UNUSED( use_your_name );
  Q_UNUSED( show_timestamp );
  Q_UNUSED( show_datestamp );
  Q_UNUSED( skip_system_message );
  Q_UNUSED( last_user_id );

  // Compact / RTL keep a simple inline layout (previews, print). Names stay out of the
  // normal bubble view below.
  if( use_chat_compact || Settings::instance().showTextInModeRTL() )
  {
    QString date_time_stamp = datetimestampToString( cm, true, false );
    QString html_date_time_stamp = date_time_stamp.isEmpty() ? date_time_stamp
      : QString( "<font color=%1>(%2)</font>" ).arg( Settings::instance().chatSystemTextColor(), date_time_stamp );
    QString html_message = QString( "%1 %2" ).arg( html_date_time_stamp, text_formatted );
    html_message += QLatin1String( "<br>" );
    return html_message;
  }

  bool is_own_message = u.isLocal();
  QString align = is_own_message ? QLatin1String( "right" ) : QLatin1String( "left" );

  // max-width caps growth so long unbroken lines wrap instead of overflowing the viewport.
  // cellpadding on the outer table adds separation QTextBrowser will not strip the way CSS
  // margin is stripped; trailing spacer row guarantees adjacent same-user bubbles never merge.
  QString bubble = QString( "<table cellspacing=\"0\" cellpadding=\"8\" border=\"0\" style=\"max-width:70%;\"><tr><td style=\"%1\">%2</td></tr></table>" )
                     .arg( bubbleCellStyle( is_own_message ), text_formatted );

  QString spacer_td = QLatin1String( "<td width=\"14%\">&nbsp;</td>" );
  QString content_td = QString( "<td align=\"%1\">%2</td>" ).arg( align, bubble );

  return bubbleVerticalSpacerHtml()
         + QLatin1String( "<table width=\"100%\" cellspacing=\"0\" cellpadding=\"2\" border=\"0\"><tr>" )
         + ( is_own_message ? spacer_td + content_td : content_td + spacer_td )
         + QLatin1String( "</tr></table>" );
}

QString GuiChatMessage::formatSystemMessage( const ChatMessage& cm, VNumber last_user_id, bool show_timestamp, bool show_datestamp, bool use_chat_compact )
{
  if( cm.message().isEmpty() )
    return QString( "" );

  QString date_time_stamp = cm.type() != ChatMessage::ImagePreview ? datetimestampToString( cm, show_timestamp, show_datestamp ) : QString( "" );

  QString html_message = QString( "<font color=%1>%2%3</font>" )
                           .arg( Settings::instance().chatSystemTextColor(),
                                 date_time_stamp.isEmpty() ? date_time_stamp : QString( "(%1) " ).arg( date_time_stamp ),
                                 cm.message() );

  if( cm.isImportant() )
  {
    html_message.prepend( textImportantPrefix() );
    html_message.append( textImportantSuffix() );
  }

  if( !use_chat_compact )
  {
    // System/notice lines (including file-transfer notices) are plain centered text, WeChat
    // notification-style -- deliberately NOT a colored/rounded "card" or bubble like real chat
    // messages get, so they read as system notices rather than something someone said.
    html_message = QString( "<table width=\"100%\" cellspacing=\"0\" cellpadding=\"4\" border=\"0\"><tr><td align=\"center\"><font size=\"-1\">%1</font></td></tr></table>" ).arg( html_message );
    html_message += bubbleVerticalSpacerHtml();
  }
  else
  {
    html_message.append( QLatin1String( "<br>" ) );
  }

  if( !use_chat_compact )
  {
    if( cm.type() != ChatMessage::Other && last_user_id != ID_SYSTEM_MESSAGE )
    {
      html_message.prepend( bubbleVerticalSpacerHtml() );
    }
    else
    {
      if( cm.isImportant() )
        html_message.prepend( bubbleVerticalSpacerHtml() );
    }
  }

  return html_message;
}

QString GuiChatMessage::chatToHtml( const Chat& c, bool skip_file_transfers, bool skip_system_message, bool force_timestamp, bool force_datestamp, bool use_chat_compact, bool skip_cannot_be_saved_messages )
{
  UserList chat_users;
  QString html_text = "";
  VNumber last_message_user_id = skip_system_message ? 0 : ID_SYSTEM_MESSAGE;
  QDateTime last_centered_ts;
  Q_UNUSED( force_timestamp );

  if( c.isDefault() )
    chat_users = UserManager::instance().userList();
  else
    chat_users = UserManager::instance().userList().fromUsersId( c.usersId() );

  User u;

  foreach( ChatMessage cm, c.messages() )
  {
    if( cm.isHeader() )
      continue;

    if( cm.isFromSystem() )
    {
      // Chat bubbles only keep file / image / voice notices; drop the rest ("Chat with…",
      // connection spam, etc.).
      if( !( cm.isFileTransfer() || cm.isImagePreview() || cm.isVoice() ) )
        continue;
      if( skip_file_transfers && ( cm.isFileTransfer() || cm.isImagePreview() ) )
        continue;
      if( skip_cannot_be_saved_messages && !cm.canBeSaved() )
        continue;
      if( !use_chat_compact && GuiChatMessage::shouldShowCenteredTimestamp( last_centered_ts, cm.timestamp() ) )
      {
        html_text += GuiChatMessage::centeredTimestampHtml( cm );
        last_centered_ts = cm.timestamp();
      }
      html_text += formatSystemMessage( cm, last_message_user_id, false, force_datestamp, use_chat_compact );
    }
    else
    {
      u = chat_users.find( cm.userId() );
      if( !u.isValid() )
      {
        u = UserManager::instance().findUser( cm.userId() );
        if( u.isValid() )
          chat_users.set( u );
      }
      if( !use_chat_compact && GuiChatMessage::shouldShowCenteredTimestamp( last_centered_ts, cm.timestamp() ) )
      {
        html_text += GuiChatMessage::centeredTimestampHtml( cm );
        last_centered_ts = cm.timestamp();
      }
      html_text += formatMessage( u, cm, last_message_user_id, false, force_datestamp, skip_system_message, false, true, use_chat_compact );
    }
    last_message_user_id = cm.isImportant() ? ID_IMPORTANT_MESSAGE : cm.userId();
  }

  return html_text;
}
