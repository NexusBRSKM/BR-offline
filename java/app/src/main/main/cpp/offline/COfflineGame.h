#pragma once

#include <vector>

#include "../main.h"
#include "../game/game.h"

// Держать в синхроне с com/byreytiz/game/offline/Offline.java
enum eOfflineAction
{
	ACT_PREVIEW_SKIN = 1,	// arg: id скина
	ACT_START_GAME,			// arg: id скина
	ACT_OPEN_CREATION,
	ACT_CANCEL_CREATION,
	ACT_FREEZE,				// arg: 0/1
	ACT_SPAWN_VEHICLE,		// arg: id модели
	ACT_DELETE_VEHICLE,
	ACT_TELEPORT,			// arg: индекс точки спавна
	ACT_SET_MONEY,			// arg: сумма
	ACT_SPEEDO_CLICK,		// arg: eSpeedoButton
	ACT_OPEN_RADIAL,
};

enum eSpeedoButton
{
	SPEEDO_ENGINE = 0,
	SPEEDO_LIGHTS,
	SPEEDO_TURN_LEFT,
	SPEEDO_TURN_RIGHT,
	SPEEDO_EMERGENCY,
	SPEEDO_DOORS,
};

struct OFFLINE_VEHICLE
{
	CVehicle* pVehicle;
	float fMileage;
	int iEngine;
	int iLights;
	int iLock;
	int iTurn;		// 0 выкл, 1 левый, 2 правый, 3 аварийка
};

class COfflineGame
{
public:
	COfflineGame();

	// вызывать только из игрового потока
	void Process();

	bool IsSpawned() const { return m_iState == STATE_PLAYING; }
	CVehicle* FindVehicle(VEHICLE_TYPE* pGtaVehicle);
	CVehicle* GetCurrentVehicle();

	// можно вызывать из любого потока
	static void PushAction(int iAction, int iArg);
	static void PushCommand(const char* szCommand);

private:
	enum eState
	{
		STATE_BOOT = 0,
		STATE_WAIT_UI,
		STATE_CREATION,
		STATE_PLAYING,
	};

	void Spawn(int iSpawn);
	void SetGameHud(bool bShow);
	void ProcessActions();
	void HandleAction(int iAction, int iArg);
	void HandleCommand(const char* szCommand);
	void ProcessDeath(CPlayerPed* pPed);
	void ProcessVehicle(CPlayerPed* pPed);
	void SetSkin(int iSkin);
	void OpenCreation();
	void ProcessCreationCamera();
	void CloseCreation();
	void SpawnVehicle(int iModel);
	void DeleteCurrentVehicle();
	void RemoveVehicleAt(size_t i);
	void Teleport(int iSpawn);
	void SpeedoClick(int iButton);
	OFFLINE_VEHICLE* FindEntry(VEHICLE_TYPE* pGtaVehicle);
	OFFLINE_VEHICLE* CurrentEntry();

	std::vector<OFFLINE_VEHICLE> m_vehicles;
	int m_iState;
	int m_iSpawn;
	int m_iSkin;
	uint32_t m_dwBootTick;
	uint32_t m_dwWastedTick;
	uint32_t m_dwCameraTick;
	uint32_t m_dwSpeedTick;
	bool m_bWasted;
	bool m_bSpeedVisible;
};

extern COfflineGame* pOffline;
