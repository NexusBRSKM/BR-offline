#pragma once

#include "util/SingleProducerConsumer.h"

#define MAX_MESSAGE_LENGTH	144
#define MAX_CHAT_INPUT		300

struct BUFFERED_COMMAND_CHAT
{
	char buff[MAX_CHAT_INPUT];
};

// Чат рисуется в Java (gui/chat/ChatManager). Здесь только приём сообщений и ввод.
class CChatWindow
{
public:
	CChatWindow();

	void AddChatMessage(char* szNick, uint32_t dwNickColor, char* szMessage);
	void AddInfoMessage(char* szFormat, ...);
	void AddDebugMessage(char* szFormat, ...);
	void AddDebugMessageNonFormatted(char* szStr);
	void AddClientMessage(uint32_t dwColor, char* szStr);
	void SetLowerBound(int bound) {}

	// игровой поток: разбирает то, что ввёл игрок
	void ProcessPushedCommands();

public:
	bool m_bPendingReInit;	// выставляется настройками клиента, Java-чату не нужен
	DataStructures::SingleProducerConsumer<BUFFERED_COMMAND_CHAT> bufferedChat;

private:
	// строка в UTF-8, цвета в формате RRGGBBAA
	void Push(const char* szString, uint32_t dwColor);
};

// вызывается только из UI-потока (ChatManager.sendChatMessages)
void ChatWindowInputHandler(const char* str);
