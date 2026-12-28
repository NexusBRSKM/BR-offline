#include "main.h"
#include "chatwindow.h"
#include "settings.h"
#include "offline/COfflineGame.h"
#include "util/CJavaWrapper.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

extern CSettings* pSettings;
extern CChatWindow* pChatWindow;

CChatWindow::CChatWindow()
{
	m_bPendingReInit = false;
}

void CChatWindow::Push(const char* szString, uint32_t dwColor)
{
	if (!g_pJavaWrapper) return;

	char szLine[640];
	snprintf(szLine, sizeof(szLine), "{%06X}%s", dwColor >> 8, szString);

	// управляющие символы в TextView не нужны
	for (char* p = szLine; *p; p++)
	{
		if ((unsigned char)*p < ' ') *p = ' ';
	}

	g_pJavaWrapper->AddChatMessage(szLine);
}

void CChatWindow::AddChatMessage(char* szNick, uint32_t dwNickColor, char* szMessage)
{
	char szText[512];
	snprintf(szText, sizeof(szText), "%s:{FFFFFF} %s", szNick, szMessage);
	Push(szText, dwNickColor | 0x000000FF);
}

void CChatWindow::AddInfoMessage(char* szFormat, ...)
{
	char szText[512] = { 0 };
	va_list args;
	va_start(args, szFormat);
	vsnprintf(szText, sizeof(szText), szFormat, args);
	va_end(args);
	Push(szText, 0x00C8C8FF);
}

void CChatWindow::AddDebugMessage(char* szFormat, ...)
{
	char szText[512] = { 0 };
	va_list args;
	va_start(args, szFormat);
	vsnprintf(szText, sizeof(szText), szFormat, args);
	va_end(args);
	Push(szText, 0xBEBEBEFF);
}

void CChatWindow::AddDebugMessageNonFormatted(char* szStr)
{
	Push(szStr, 0xBEBEBEFF);
}

void CChatWindow::AddClientMessage(uint32_t dwColor, char* szStr)
{
	Push(szStr, dwColor);
}

void CChatWindow::ProcessPushedCommands()
{
	BUFFERED_COMMAND_CHAT* pCmd = nullptr;
	while ((pCmd = bufferedChat.ReadLock()))
	{
		if (pCmd->buff[0] == '/')
		{
			COfflineGame::PushCommand(pCmd->buff);
		}
		else
		{
			char szNick[MAX_PLAYER_NAME + 1];
			strncpy(szNick, pSettings->GetReadOnly().szNickName, MAX_PLAYER_NAME);
			szNick[MAX_PLAYER_NAME] = '\0';
			AddChatMessage(szNick, 0xFFFFFFFF, pCmd->buff);
		}

		bufferedChat.ReadUnlock();
	}
}

void ChatWindowInputHandler(const char* str)
{
	if (!str || *str == '\0' || !pChatWindow) return;

	if (!strcmp(str, "/hud"))
	{
		char szNick[MAX_PLAYER_NAME + 1];
		strncpy(szNick, pSettings->GetReadOnly().szNickName, MAX_PLAYER_NAME);
		szNick[MAX_PLAYER_NAME] = '\0';
		pChatWindow->AddChatMessage(szNick, 0xFFFFFFFF, (char*)str);
		g_pJavaWrapper->ShowClientSettings();
		return;
	}

	if (str[0] == '/')
	{
		char szNick[MAX_PLAYER_NAME + 1];
		strncpy(szNick, pSettings->GetReadOnly().szNickName, MAX_PLAYER_NAME);
		szNick[MAX_PLAYER_NAME] = '\0';
		pChatWindow->AddChatMessage(szNick, 0xFFFFFFFF, (char*)str);
	}

	BUFFERED_COMMAND_CHAT* pCmd = pChatWindow->bufferedChat.WriteLock();
	strncpy(pCmd->buff, str, MAX_CHAT_INPUT - 1);
	pCmd->buff[MAX_CHAT_INPUT - 1] = '\0';
	pChatWindow->bufferedChat.WriteUnlock();
}
