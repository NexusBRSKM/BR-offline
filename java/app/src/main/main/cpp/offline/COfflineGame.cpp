#include "COfflineGame.h"
#include "../chatwindow.h"

#include "../main.h"
#include "../settings.h"
#include "../gui/gui.h"
#include "../debug.h"
#include "../util/CJavaWrapper.h"
#include "../game/util.h"
#include "../util/armhook.h"

#include <math.h>

extern CChatWindow* pChatWindow;
#include <pthread.h>
#include <string>
#include <stdlib.h>
#include <time.h>

extern CGame* pGame;
extern CGUI* pGUI;
extern CSettings* pSettings;

namespace
{
	struct SPAWN_POINT
	{
		const char* szName;
		float x, y, z, a;
	};

	const SPAWN_POINT g_Spawns[] = {
		{ "Батырево", 1800.0198f, 2503.1201f, 15.8954f, 301.1071f },
		{ "Арзамас", -113.0001f, 982.4062f, 12.0187f, 177.2918f },
		{ "Южка", 2748.5759f, -2445.9572f, 21.6875f, 258.3542f },
	};
	const int SPAWN_COUNT = sizeof(g_Spawns) / sizeof(g_Spawns[0]);

	const int DEFAULT_SKIN = 79;
	const size_t MAX_OFFLINE_VEHICLES = 5;
	// стандартный диапазон транспорта GTA SA; расширить, если в кэше есть модели выше
	const int VEHICLE_MODEL_MIN = 400;
	const int VEHICLE_MODEL_MAX = 611;

	// проект собирается с -fpack-struct=1, поэтому выравнивание мьютекса задано явно
	pthread_mutex_t g_mutex __attribute__((aligned(8))) = PTHREAD_MUTEX_INITIALIZER;

	struct ACTION { int iAction; int iArg; };
	std::vector<ACTION> g_actions;
	std::vector<std::string> g_commands;

	void Notify(const char* szText, bool bError = false)
	{
		if (!g_pJavaWrapper) return;
		std::string text(szText);
		char szAction[] = "";
		char szButton[] = "";
		g_pJavaWrapper->ShowNotification(bError ? 2 : 3, &text[0], 4, szAction, szButton);
	}
}

COfflineGame::COfflineGame()
{
	m_iState = STATE_BOOT;
	m_iSpawn = 0;
	m_iSkin = DEFAULT_SKIN;
	m_dwBootTick = 0;
	m_dwWastedTick = 0;
	m_dwCameraTick = 0;
	m_dwSpeedTick = 0;
	m_bWasted = false;
	m_bSpeedVisible = false;
}

void COfflineGame::PushAction(int iAction, int iArg)
{
	pthread_mutex_lock(&g_mutex);
	ACTION action = { iAction, iArg };
	g_actions.push_back(action);
	pthread_mutex_unlock(&g_mutex);
}

void COfflineGame::PushCommand(const char* szCommand)
{
	pthread_mutex_lock(&g_mutex);
	g_commands.push_back(std::string(szCommand));
	pthread_mutex_unlock(&g_mutex);
}

void COfflineGame::Process()
{
	if (!GamePool_FindPlayerPed()) return;
	CPlayerPed* pPed = pGame->FindPlayerPed();
	if (!pPed) return;

	if (m_iState == STATE_BOOT)
	{
		if (!m_dwBootTick) m_dwBootTick = GetTickCount();
		if (GetTickCount() - m_dwBootTick < 1000) return;

		srand(time(nullptr));
		m_iSpawn = rand() % SPAWN_COUNT;
		Spawn(m_iSpawn);
		SetGameHud(false);
		pPed->TogglePlayerControllable(false);

		m_iState = STATE_WAIT_UI;
		// Java решает: персонаж уже создан (ACT_START_GAME) или нужен экран создания
		g_pJavaWrapper->StartOfflineSession(m_iSpawn);
		return;
	}

	ProcessActions();

	if (m_iState == STATE_CREATION)
	{
		ProcessCreationCamera();
	}
	else if (m_iState == STATE_PLAYING)
	{
		ProcessDeath(pPed);
		ProcessVehicle(pPed);
	}
}

void COfflineGame::Spawn(int iSpawn)
{
	const SPAWN_POINT& point = g_Spawns[iSpawn];
	CPlayerPed* pPed = pGame->FindPlayerPed();
	CCamera* pCamera = pGame->GetCamera();

	pCamera->Restore();
	pCamera->SetBehindPlayer();

	if (m_iState != STATE_BOOT) pPed->SetInitialState();

	pGame->RefreshStreamingAt(point.x, point.y);

	VECTOR vecPos;
	vecPos.X = point.x;
	vecPos.Y = point.y;
	vecPos.Z = point.z;
	pPed->RestartIfWastedAt(&vecPos, point.a);
	pPed->SetModelIndex(m_iSkin);
	pPed->ClearAllWeapons();
	pPed->ResetDamageEntity();

	pGame->DisableTrainTraffic();
	pGame->SetWorldTime(12, 0);
	pGame->SetWorldWeather(10);

	// CCamera::Fade
	WriteMemory(g_libGTASA + 0x36EA2C, (uintptr_t)"\x70\x47", 2); // bx lr

	pPed->TeleportTo(point.x, point.y, point.z + 0.5f);
	pPed->ForceTargetRotation(point.a);
	pPed->SetHealth(100.0f);
}

void COfflineGame::SetGameHud(bool bShow)
{
	if (bShow)
	{
		bool bJavaHud = pSettings && pSettings->GetReadOnly().iHud;
		*(uint8_t*)(g_libGTASA + 0x7165E8) = bJavaHud ? 0 : 1;
		if (bJavaHud) g_pJavaWrapper->ShowHud();
		else g_pJavaWrapper->HideHud();

		pGame->DisplayWidgets(true);
		pGame->DisplayHUD(true);

		g_pJavaWrapper->ShowRadar();
		g_pJavaWrapper->HideGPS();
		g_pJavaWrapper->HideZona();
		g_pJavaWrapper->HideX2();
	}
	else
	{
		g_pJavaWrapper->HideHud();
		pGame->DisplayWidgets(false);
		pGame->DisplayHUD(false);
	}
}

void COfflineGame::ProcessActions()
{
	std::vector<ACTION> actions;
	std::vector<std::string> commands;

	pthread_mutex_lock(&g_mutex);
	actions.swap(g_actions);
	commands.swap(g_commands);
	pthread_mutex_unlock(&g_mutex);

	for (size_t i = 0; i < actions.size(); i++)
		HandleAction(actions[i].iAction, actions[i].iArg);

	for (size_t i = 0; i < commands.size(); i++)
		HandleCommand(commands[i].c_str());
}

void COfflineGame::HandleAction(int iAction, int iArg)
{
	CPlayerPed* pPed = pGame->FindPlayerPed();

	// пока персонаж не в игре, принимаются только действия экрана создания
	if (m_iState != STATE_PLAYING && iAction != ACT_PREVIEW_SKIN && iAction != ACT_START_GAME &&
		iAction != ACT_OPEN_CREATION && iAction != ACT_CANCEL_CREATION && iAction != ACT_SET_MONEY)
		return;

	switch (iAction)
	{
	case ACT_OPEN_CREATION:
		OpenCreation();
		break;
	case ACT_PREVIEW_SKIN:
		if (m_iState == STATE_CREATION && IsPedModel(iArg)) pPed->SetModelIndex(iArg);
		break;
	case ACT_START_GAME:
		SetSkin(iArg);
		CloseCreation();
		break;
	case ACT_CANCEL_CREATION:
		SetSkin(m_iSkin);
		CloseCreation();
		break;
	case ACT_FREEZE:
		pPed->TogglePlayerControllable(iArg == 0);
		break;
	case ACT_SPAWN_VEHICLE:
		SpawnVehicle(iArg);
		break;
	case ACT_DELETE_VEHICLE:
		DeleteCurrentVehicle();
		break;
	case ACT_TELEPORT:
		Teleport(iArg);
		break;
	case ACT_SET_MONEY:
		pGame->ResetLocalMoney();
		pGame->AddToLocalMoney(iArg);
		break;
	case ACT_SPEEDO_CLICK:
		SpeedoClick(iArg);
		break;
	case ACT_OPEN_RADIAL:
	{
		OFFLINE_VEHICLE* pEntry = CurrentEntry();
		if (pEntry && !pPed->IsAPassenger())
		{
			g_pJavaWrapper->ShowRadial(false, pEntry->iEngine != 0, pEntry->iLock != 0, pEntry->iLights != 0,
				false, false, pEntry->iEngine != 0, false);
		}
		else
		{
			Notify("Вы не за рулём", true);
		}
		break;
	}
	}
}

void COfflineGame::HandleCommand(const char* szCommand)
{
	if (m_iState != STATE_PLAYING) return;

	int iArg = 0;
	if (!strcmp(szCommand, "/menu"))
	{
		// запасной вход в паузу: с выключенным кастомным HUD мини-карта не нажимается
		g_pJavaWrapper->OpenPause();
	}
	else if (!strcmp(szCommand, "/help"))
	{
		pChatWindow->AddInfoMessage("Команды: /veh [400-611], /delveh, /spawn, /pos, /dl, /fpsinfo, /hud, /menu");
	}
	else if (!strcmp(szCommand, "/dl"))
	{
		if (pGUI) pGUI->m_bMemDebugOn = !pGUI->m_bMemDebugOn;
	}
	else if (!strcmp(szCommand, "/fpsinfo") || !strcmp(szCommand, "/debug"))
	{
		CDebugInfo::ToggleDebugDraw();
	}
	else if (sscanf(szCommand, "/veh %d", &iArg) == 1)
	{
		SpawnVehicle(iArg);
	}
	else if (!strcmp(szCommand, "/veh"))
	{
		Notify("Использование: /veh [400-611]", true);
	}
	else if (!strcmp(szCommand, "/delveh"))
	{
		DeleteCurrentVehicle();
	}
	else if (!strcmp(szCommand, "/spawn"))
	{
		Teleport(rand() % SPAWN_COUNT);
	}
	else if (!strcmp(szCommand, "/pos"))
	{
		MATRIX4X4 mat;
		pGame->FindPlayerPed()->GetMatrix(&mat);
		char szText[128];
		snprintf(szText, sizeof(szText), "X: %.4f Y: %.4f Z: %.4f", mat.pos.X, mat.pos.Y, mat.pos.Z);
		Log("%s", szText);
		Notify(szText);
	}
	else
	{
		Notify("Неизвестная команда. Список: пауза → Команды", true);
	}
}

void COfflineGame::ProcessDeath(CPlayerPed* pPed)
{
	uint8_t byteTrigger = pPed->GetActionTrigger();

	if (!m_bWasted)
	{
		if (byteTrigger == ACTION_DEATH || pPed->IsDead())
		{
			pPed->TogglePlayerControllable(true);
			pPed->SetHealth(0.0f);
			pPed->SetDead();
			m_bWasted = true;
			m_dwWastedTick = GetTickCount();
		}
		return;
	}

	// игра сама поднимает игрока в точке RestartIfWastedAt, после этого переносим на случайный спавн
	if (byteTrigger != ACTION_WASTED && byteTrigger != ACTION_DEATH &&
		pPed->GetHealth() > 0.0f && GetTickCount() - m_dwWastedTick > 1000)
	{
		m_bWasted = false;
		m_iSpawn = rand() % SPAWN_COUNT;
		Spawn(m_iSpawn);
		SetGameHud(true);
		pPed->TogglePlayerControllable(true);
	}
}

void COfflineGame::SetSkin(int iSkin)
{
	if (!IsPedModel(iSkin)) iSkin = DEFAULT_SKIN;
	m_iSkin = iSkin;
	pGame->FindPlayerPed()->SetModelIndex(iSkin);
}

void COfflineGame::OpenCreation()
{
	CPlayerPed* pPed = pGame->FindPlayerPed();
	if (pPed->IsInVehicle())
	{
		MATRIX4X4 mat;
		pPed->GetMatrix(&mat);
		pPed->RemoveFromVehicleAndPutAt(mat.pos.X + 2.0f, mat.pos.Y, mat.pos.Z + 0.5f);
	}

	if (m_bSpeedVisible)
	{
		g_pJavaWrapper->HideSpeed();
		m_bSpeedVisible = false;
	}
	SetGameHud(false);
	pPed->TogglePlayerControllable(false);
	pPed->ForceTargetRotation(g_Spawns[m_iSpawn].a);
	m_dwCameraTick = GetTickCount();
	m_iState = STATE_CREATION;
}

// плавный наезд камеры на персонажа (по мотивам copymatrp)
void COfflineGame::ProcessCreationCamera()
{
	MATRIX4X4 mat;
	pGame->FindPlayerPed()->GetMatrix(&mat);

	float t = (float)(GetTickCount() - m_dwCameraTick) / 1500.0f;
	if (t > 1.0f) t = 1.0f;
	t = t * t * (3.0f - 2.0f * t);

	float fAngle = g_Spawns[m_iSpawn].a * 3.14159265f / 180.0f;
	float fx = -sinf(fAngle);
	float fy = cosf(fAngle);
	// вправо с точки зрения камеры: персонаж остаётся левее панели
	float rx = -fy;
	float ry = fx;

	const float fShift = 0.35f;
	float fDistance = 6.0f + (3.2f - 6.0f) * t;

	CCamera* pCamera = pGame->GetCamera();
	pCamera->SetPosition(mat.pos.X + fx * fDistance + rx * fShift, mat.pos.Y + fy * fDistance + ry * fShift,
		mat.pos.Z + 0.5f, 0.0f, 0.0f, 0.0f);
	pCamera->LookAtPoint(mat.pos.X + rx * fShift, mat.pos.Y + ry * fShift, mat.pos.Z, 2);
}

void COfflineGame::CloseCreation()
{
	CCamera* pCamera = pGame->GetCamera();
	pCamera->Restore();
	pCamera->SetBehindPlayer();

	m_iState = STATE_PLAYING;
	SetGameHud(true);
	pGame->FindPlayerPed()->TogglePlayerControllable(true);
}

void COfflineGame::SpawnVehicle(int iModel)
{
	if (iModel < VEHICLE_MODEL_MIN || iModel > VEHICLE_MODEL_MAX || !GetModelInfoByID(iModel))
	{
		Notify("Такой модели транспорта нет", true);
		return;
	}

	CPlayerPed* pPed = pGame->FindPlayerPed();

	// удаляем самую старую машину, но не ту, в которой сидит игрок
	while (m_vehicles.size() >= MAX_OFFLINE_VEHICLES)
		RemoveVehicleAt(CurrentEntry() == &m_vehicles[0] ? 1 : 0);

	MATRIX4X4 mat;
	pPed->GetMatrix(&mat);

	CVehicle* pVehicle = pGame->NewVehicle(iModel, mat.pos.X + 4.0f, mat.pos.Y, mat.pos.Z, 0.0f, false);
	if (!pVehicle || !pVehicle->m_pVehicle)
	{
		delete pVehicle;
		Notify("Не удалось создать транспорт", true);
		return;
	}

	pVehicle->SetEngineState(1);

	OFFLINE_VEHICLE entry;
	entry.pVehicle = pVehicle;
	entry.fMileage = 0.0f;
	entry.iEngine = 1;
	entry.iLights = 0;
	entry.iLock = 0;
	entry.iTurn = 0;
	m_vehicles.push_back(entry);
}

void COfflineGame::RemoveVehicleAt(size_t i)
{
	delete m_vehicles[i].pVehicle;
	m_vehicles.erase(m_vehicles.begin() + i);
}

void COfflineGame::DeleteCurrentVehicle()
{
	OFFLINE_VEHICLE* pEntry = CurrentEntry();
	if (!pEntry)
	{
		Notify("Вы не в транспорте", true);
		return;
	}

	CVehicle* pVehicle = pEntry->pVehicle;
	for (size_t i = 0; i < m_vehicles.size(); i++)
	{
		if (m_vehicles[i].pVehicle == pVehicle)
		{
			RemoveVehicleAt(i);
			break;
		}
	}
}

void COfflineGame::Teleport(int iSpawn)
{
	if (iSpawn < 0 || iSpawn >= SPAWN_COUNT) return;

	m_iSpawn = iSpawn;
	const SPAWN_POINT& point = g_Spawns[iSpawn];
	CPlayerPed* pPed = pGame->FindPlayerPed();

	pGame->RefreshStreamingAt(point.x, point.y);
	if (pPed->IsInVehicle())
		pPed->RemoveFromVehicleAndPutAt(point.x, point.y, point.z + 0.5f);
	else
		pPed->TeleportTo(point.x, point.y, point.z + 0.5f);
	pPed->ForceTargetRotation(point.a);

	VECTOR vecPos;
	vecPos.X = point.x;
	vecPos.Y = point.y;
	vecPos.Z = point.z;
	pPed->RestartIfWastedAt(&vecPos, point.a);
	pGame->GetCamera()->SetBehindPlayer();
	Notify(point.szName);
}

void COfflineGame::SpeedoClick(int iButton)
{
	OFFLINE_VEHICLE* pEntry = CurrentEntry();
	if (!pEntry || pGame->FindPlayerPed()->IsAPassenger()) return;

	switch (iButton)
	{
	case SPEEDO_ENGINE:
		pEntry->iEngine ^= 1;
		pEntry->pVehicle->SetEngineState(pEntry->iEngine);
		break;
	case SPEEDO_LIGHTS:
		pEntry->iLights ^= 1;
		pEntry->pVehicle->SetLightsState(pEntry->iLights);
		break;
	case SPEEDO_TURN_LEFT:
		pEntry->iTurn = pEntry->iTurn == 1 ? 0 : 1;
		break;
	case SPEEDO_TURN_RIGHT:
		pEntry->iTurn = pEntry->iTurn == 2 ? 0 : 2;
		break;
	case SPEEDO_EMERGENCY:
		pEntry->iTurn = pEntry->iTurn == 3 ? 0 : 3;
		break;
	case SPEEDO_DOORS:
		pEntry->iLock ^= 1;
		pEntry->pVehicle->SetDoorState(pEntry->iLock);
		break;
	}
}

void COfflineGame::ProcessVehicle(CPlayerPed* pPed)
{
	bool bDriver = pPed->IsInVehicle() && !pPed->IsAPassenger();
	OFFLINE_VEHICLE* pEntry = bDriver ? CurrentEntry() : nullptr;

	if (!pEntry)
	{
		if (m_bSpeedVisible)
		{
			g_pJavaWrapper->HideSpeed();
			m_bSpeedVisible = false;
		}
		return;
	}

	uint32_t dwNow = GetTickCount();
	if (m_bSpeedVisible && dwNow - m_dwSpeedTick < 100) return;

	VECTOR vecSpeed;
	pEntry->pVehicle->GetMoveSpeedVector(&vecSpeed);
	float fSpeed = sqrtf(vecSpeed.X * vecSpeed.X + vecSpeed.Y * vecSpeed.Y + vecSpeed.Z * vecSpeed.Z) * 180.0f;

	if (m_bSpeedVisible) pEntry->fMileage += fSpeed * (float)(dwNow - m_dwSpeedTick) / 3600000.0f;
	m_dwSpeedTick = dwNow;

	if (!m_bSpeedVisible)
	{
		g_pJavaWrapper->ShowSpeed();
		m_bSpeedVisible = true;
	}

	g_pJavaWrapper->UpdateSpeedInfo((int)fSpeed, 100, (int)pEntry->pVehicle->GetHealth(), (int)pEntry->fMileage,
		pEntry->iEngine, pEntry->iLights, pEntry->iTurn, pEntry->iLock);
}

OFFLINE_VEHICLE* COfflineGame::FindEntry(VEHICLE_TYPE* pGtaVehicle)
{
	if (!pGtaVehicle) return nullptr;
	for (size_t i = 0; i < m_vehicles.size(); i++)
	{
		if (m_vehicles[i].pVehicle->m_pVehicle == pGtaVehicle)
			return &m_vehicles[i];
	}
	return nullptr;
}

OFFLINE_VEHICLE* COfflineGame::CurrentEntry()
{
	CPlayerPed* pPed = pGame->FindPlayerPed();
	if (!pPed || !pPed->IsInVehicle()) return nullptr;
	return FindEntry(pPed->GetGtaVehicle());
}

CVehicle* COfflineGame::FindVehicle(VEHICLE_TYPE* pGtaVehicle)
{
	OFFLINE_VEHICLE* pEntry = FindEntry(pGtaVehicle);
	return pEntry ? pEntry->pVehicle : nullptr;
}

CVehicle* COfflineGame::GetCurrentVehicle()
{
	OFFLINE_VEHICLE* pEntry = CurrentEntry();
	return pEntry ? pEntry->pVehicle : nullptr;
}
