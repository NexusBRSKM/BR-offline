#include "CSkyBox.h"
#include "../game/game.h"
#include "../game/CVector.h"
#include "../gui/gui.h"
#include "../settings.h"

extern CGame *pGame;
extern CGUI *pGUI;
extern CSettings *pSettings;

CObject* CSkyBox::m_pSkyObject = nullptr;
RwTexture* pSkyTexture = nullptr;

const char *CSkyBox::m_TextureName = nullptr;

bool CSkyBox::m_bNeedRender = true;
float CSkyBox::m_fRotSpeed = 0.01f;

uint8_t pChangeTime;
MATRIX4X4* RwMatrixMultiplyByVector(VECTOR* out, MATRIX4X4* a2, VECTOR* in);

void CSkyBox::Initialise()
{
	if (!pGame || !g_libGTASA)
		return;

	auto* dwModelArray = (uintptr_t*)(g_libGTASA + 0x87BF48);
	if (!dwModelArray[18659])
		return;

	m_pSkyObject = CreateObjectScaled(18659, 2.92f);

	SetTexture("daily_sky_1");
}

void CSkyBox::Process()
{
	return;
}

void RwMatrixScale(MATRIX4X4* matrix, CVector* vecScale)
{
	VECTOR vector = vecScale->Get();

	RwMatrixScale(matrix, &vector);
}

CObject* CSkyBox::CreateObjectScaled(int iModel, float fScale)
{
	if (!pGame)
		return nullptr;

	auto *vecRot = new CVector();
	auto *vecScale = new CVector(fScale);

	auto *object = pGame->NewObject(iModel, 0.0f, 0.0f, 0.0f, vecRot->Get(), fScale + 10.7f);
	if (!object || !object->m_pEntity)
	{
		delete vecRot;
		delete vecScale;
		return nullptr;
	}

	*(uint32_t*)((uintptr_t)object->m_pEntity + 28) &= 0xFFFFFFFE;
	*(uint8_t*)((uintptr_t)object->m_pEntity + 29) |= 1;

	object->RemovePhysical();

	MATRIX4X4 matrix;
	object->GetMatrix(&matrix);

	RwMatrixScale(&matrix, vecScale);

	object->SetMatrix(matrix);
	object->UpdateRwMatrixAndFrame();

	*(uint8_t*)((uintptr_t)object->m_pEntity + 29) |= 1;
	object->AddPhysical();

	return object;
}

void CSkyBox::ReTexture()
{
	if (!m_pSkyObject || !m_pSkyObject->m_pEntity)
		return;

	int iHours = 12;	// в офлайне всегда полдень (см. COfflineGame::Spawn)

	if (pChangeTime != iHours)
	{
		pChangeTime = iHours;
		
		/*if (iHours >= 5 && iHours <= 22)
		  SetTexture("lkskybox");

		else if (iHours >= 23 && iHours <= 5)
		  SetTexture("skyboxnight");*/

		if (iHours >= 0 && iHours <= 5)
			SetTexture("night_sky_1");

		if (iHours >= 6 && iHours <= 10)
			SetTexture("afternoon_sky_1");

		if (iHours >= 11 && iHours <= 18)
			SetTexture("daily_sky_1");

		if (iHours >= 19 && iHours <= 24)
			SetTexture("evening_sky_1");
	}

	uintptr_t pAtomic = m_pSkyObject->m_pEntity->m_RwObject;
	if (!pAtomic)
		return;

	if (!*(uintptr_t*)(pAtomic + 4))
		return;

//                DeActivateDirectional
	((void(*)())(g_libGTASA + 0x559EF8 + 1))();

//                SetFullAmbient
	((void*(*)())(g_libGTASA + 0x559FC8 + 1))();

//                SetAmbientColours
	((void(*)())(g_libGTASA + 0x559FEC + 1))();

//                RwFrameForAllObjects
	((uintptr_t(*)(uintptr_t, uintptr_t, CObject*))(g_libGTASA + 0x1AEE2C + 1))(*(uintptr_t*)(pAtomic + 4), (uintptr_t)RwFrameForAllObjectsCallback, m_pSkyObject);
}

uintptr_t CSkyBox::RwFrameForAllObjectsCallback(uintptr_t object, CObject* pObject)
{
	if (*(uint8_t*)object != 1)
		return object;

	uintptr_t pAtomic = object;
	RpGeometry* pGeom = *(RpGeometry * *)(pAtomic + 24);
	if (!pGeom)
		return object;

	int numMats = pGeom->matList.numMaterials;
	if (numMats > 16)
		numMats = 16;

	for (int i = 0; i < numMats; i++)
	{
		RpMaterial* pMaterial = pGeom->matList.materials[i];
		if (!pMaterial)
			continue;

		if (pSkyTexture)
			pMaterial->texture = pSkyTexture;
	}

	return object;
}

void CSkyBox::SetTexture(const char *texName)
{
	if (texName == nullptr)
		return;

	m_TextureName = texName;
	pSkyTexture = (RwTexture*)LoadTextureFromDB("samp", texName);
}

void CSkyBox::SetRotSpeed(float speed)
{
	m_fRotSpeed = speed;
}

bool CSkyBox::IsNeedRender()
{
	return m_bNeedRender;
}

CObject *CSkyBox::GetSkyObject()
{
	return m_pSkyObject;
}
