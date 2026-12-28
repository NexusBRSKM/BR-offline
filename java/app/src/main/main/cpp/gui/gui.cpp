#include <math.h>
#include "../main.h"
#include "gui.h"
#include "../game/game.h"
#include "../game/RW/RenderWare.h"
#include "../chatwindow.h"
#include "../settings.h"
#include "../util/CJavaWrapper.h"
#include "../util/util.h"
#include "../game/vehicle.h"

extern CChatWindow *pChatWindow;
extern CSettings *pSettings;
extern CJavaWrapper *g_pJavaWrapper;

void ImGui_ImplRenderWare_RenderDrawData(ImDrawData* draw_data);
void ImGui_ImplRenderWare_NewFrame();
void ImGui_ImplRenderWare_ShutDown();
bool ImGui_ImplRenderWare_Init();

#define MULT_X	0.00052083333f	// *1920
#define MULT_Y	0.00092592592f 	// *1080

CGUI::CGUI()
{
	Log("BRGUI LOAD..");

	m_bMouseDown = 0;
	m_vTouchPos = ImVec2(-1, -1);
	m_bNextClear = false;
	m_bNeedClearMousePos = false;

	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO &io = ImGui::GetIO();

	ImGui_ImplRenderWare_Init();

	m_vecScale.x = io.DisplaySize.x * MULT_X;
	m_vecScale.y = io.DisplaySize.y * MULT_Y;
	
	m_fFontSize = ScaleY( pSettings->GetReadOnly().fFontSize );

	Log("GUI | Scale factor: %f, %f Font size: %f", m_vecScale.x, m_vecScale.y, m_fFontSize);
	ImGuiStyle& style = ImGui::GetStyle();
	style.ScrollbarSize = ScaleY(55.0f);
	style.WindowBorderSize = 0.0f;
	ImGui::StyleColorsDark();

	char path[0xFF];
	sprintf(path, "%sSAMP/fonts/%s", g_pszStorage, pSettings->GetReadOnly().szFont);
	static const ImWchar ranges[] = 
	{
		0x0020, 0x0080,
		0x00A0, 0x00C0,
		0x0400, 0x0460,
		0x0490, 0x04A0,
		0x2010, 0x2040,
		0x20A0, 0x20B0,
		0x2110, 0x2130,
		0
	};
	//Log("GUI | Loading font: %s", pSettings->GetReadOnly().szFont);
	m_pFont = io.Fonts->AddFontFromFileTTF(path, m_fFontSize, nullptr, ranges);
	//Log("GUI | ImFont pointer = 0x%X", m_pFont);

	style.WindowRounding = 0.0f;

	m_pSplashTexture = nullptr;

	m_pSplashTexture = (RwTexture*)LoadTextureFromDB("txd", "splash_icon");

	CRadarRect::LoadTextures();

	m_bKeysStatus = false;
}

CGUI::~CGUI()
{
	ImGui_ImplRenderWare_ShutDown();
	ImGui::DestroyContext();
}


void CGUI::PreProcessInput()
{
	ImGuiIO& io = ImGui::GetIO();

	io.MousePos = m_vTouchPos;
	io.MouseDown[0] = m_bMouseDown;
	if (!m_bNeedClearMousePos && m_bNextClear)
	{
		m_bNextClear = false;
	}
	if (m_bNeedClearMousePos && m_bNextClear)
	{
		io.MousePos = ImVec2(-1, -1);
		m_bNextClear = true;
	}
}

void CGUI::CoordsRadar(CRect* rect)
{
        rect->left=83.0f;
        rect->bottom=57.0f;
        rect->right=25.0f;
        rect->top=25.0f;
}

void CGUI::PostProcessInput()
{
	ImGuiIO& io = ImGui::GetIO();

	if (m_bNeedClearMousePos && io.MouseDown[0])
	{
		return;
	}

	if (m_bNeedClearMousePos && !io.MouseDown[0])
	{
		io.MousePos = ImVec2(-1, -1);
		m_bNextClear = true;
	}
}
#include "..//debug.h"
extern CGame* pGame;

static float EntityDistanceFromCamera(ENTITY_TYPE* pEntity)
{
	if (!pEntity || !pEntity->mat || pEntity->vtable == SA_ADDR(0x5C7358))
		return 100000.0f;

	float x = pEntity->mat->pos.X - *(float*)(SA_ADDR(0x8B1134));
	float y = pEntity->mat->pos.Y - *(float*)(SA_ADDR(0x8B1138));
	float z = pEntity->mat->pos.Z - *(float*)(SA_ADDR(0x8B113C));

	return sqrtf(x * x + y * y + z * z);
}

// Подпись над объектом: размеры, модель, позиция, скорость
void CGUI::DrawTextureInfo(uintptr_t pEntity)
{
	ENTITY_TYPE* sEntity = (ENTITY_TYPE*)pEntity;
	if (!sEntity->mat) return;

	uint16_t usModelId = *(uint16_t*)(pEntity + 34);
	uintptr_t* pTexturesInfo = (uintptr_t*)(g_libGTASA + 0x6706E4);
	uintptr_t pTextureInfo = pTexturesInfo[usModelId];
	if (!pTextureInfo) return;

	float fDffSize = (float)(pTextureInfo << 11) / 1024.0f / 1024.0f;
	float fTexSize = (float)pTextureInfo / 1024.0f / 1024.0f;
	float fSpeed = sqrtf(sEntity->vecMoveSpeed.X * sEntity->vecMoveSpeed.X +
		sEntity->vecMoveSpeed.Y * sEntity->vecMoveSpeed.Y +
		sEntity->vecMoveSpeed.Z * sEntity->vecMoveSpeed.Z) * 180.0f;

	char szText[256];
	snprintf(szText, sizeof(szText), "DFF: %f MB\nTextures: %f MB | Model: %d\nPosition: %.2f, %.2f, %.2f\nSpeed: %.2f",
		fDffSize, fTexSize, usModelId, sEntity->mat->pos.X, sEntity->mat->pos.Y, sEntity->mat->pos.Z, fSpeed);

	VECTOR vecTag = sEntity->mat->pos;
	vecTag.Z += 0.25f + EntityDistanceFromCamera(sEntity) * 0.0475f;

	VECTOR vecOut;
	// CSprite::CalcScreenCoors
	((void (*)(VECTOR*, VECTOR*, float*, float*, bool, bool))(SA_ADDR(0x54EEC0 + 1)))(&vecTag, &vecOut, 0, 0, 0, 0);
	if (vecOut.Z < 1.0f) return;

	ImVec2 pos = ImVec2(vecOut.X, vecOut.Y);
	RenderText(pos, 0xFFFFFFFF, true, szText);
}

// Окно отладки по команде /dl
void CGUI::RenderDebugLines()
{
	static bool bShowObjects = false;

	if (m_bMemDebugOn)
	{
		ImGuiIO& io = ImGui::GetIO();
		ImGui::SetNextWindowPos(ImVec2(50.0f, io.DisplaySize.y / 2.0f - ImGui::GetFontSize() * 1.9f));
		ImGui::Begin("Debug");

		uint32_t ms_memoryAvailable = *(uint32_t*)(g_libGTASA + 0x5DE734);
		uint32_t ms_memoryUsed = *(uint32_t*)(g_libGTASA + 0x67067C);
		uint32_t storedTexels = *(uint32_t*)(g_libGTASA + 0x61B8C0);
		uint32_t maxStorage = ((int (*)(void))(g_libGTASA + 0x1BD8CD))();

		CPlayerPed* pPed = pGame->FindPlayerPed();
		if (pPed && pPed->m_pEntity && pPed->m_pEntity->mat)
		{
			ImGui::Text("Position: %.2f %.2f %.2f", pPed->m_pEntity->mat->pos.X, pPed->m_pEntity->mat->pos.Y,
				pPed->m_pEntity->mat->pos.Z);
		}
		ImGui::Text(" ");
		ImGui::Text("Memory: %u/%u MB", ms_memoryUsed >> 20, ms_memoryAvailable >> 20);
		ImGui::Text("Texture memory: %u/%u MB", (uint32_t)(storedTexels * 3.3) >> 20, (uint32_t)(maxStorage * 3.3) >> 20);
		ImGui::Text("Models requested: %u", *(uint32_t*)(g_libGTASA + 0x670680));
		ImGui::Text(" ");
		ImGui::Text("t.me/rkkdev");

		if (ImGui::Button("Objects info", ImVec2(ImGui::CalcTextSize("Objects info").x + 64, 64)))
			bShowObjects = !bShowObjects;

		ImGui::End();
	}
	else
	{
		bShowObjects = false;
	}

	if (bShowObjects)
	{
		uint32_t ms_nNoOfVisibleEntities = *(uint32_t*)(g_libGTASA + 0x8C162C);
		uintptr_t* ms_aVisibleEntityPtrs = (uintptr_t*)(g_libGTASA + 0x8C0680);
		for (uint32_t i = 0; i < ms_nNoOfVisibleEntities && i < 1000; i++)
		{
			if (ms_aVisibleEntityPtrs[i]) DrawTextureInfo(ms_aVisibleEntityPtrs[i]);
		}
	}
}

void CGUI::Render()
{
	PreProcessInput();


	if (pChatWindow)
	{
		pChatWindow->ProcessPushedCommands();
	}

	ImGui_ImplRenderWare_NewFrame();
	ImGui::NewFrame();	

	//RenderVersion();
                 
                  //RenderPosition();


	

	
	RenderDebugLines();

	CDebugInfo::Draw();

	ImGui::EndFrame();
	ImGui::Render();
	ImGui_ImplRenderWare_RenderDrawData(ImGui::GetDrawData());

	PostProcessInput();
}

bool CGUI::OnTouchEvent(int type, bool multi, int x, int y)
{


	switch(type)
	{
		case TOUCH_PUSH:
		{
			m_vTouchPos = ImVec2(x, y);
			m_bMouseDown = true;
			m_bNeedClearMousePos = false;
			break;
		}

		case TOUCH_POP:
		{
			m_bMouseDown = false;
			m_bNeedClearMousePos = true;
			break;
		}

		case TOUCH_MOVE:
		{
			m_bNeedClearMousePos = false;
			m_vTouchPos = ImVec2(x, y);
			break;
		}
	}
	return true;
}


void CGUI::RenderPosition()
{
    ImGuiIO& io = ImGui::GetIO();
    MATRIX4X4 matFromPlayer;

    CPlayerPed *pLocalPlayerPed = pGame->FindPlayerPed();
    pLocalPlayerPed->GetMatrix(&matFromPlayer);

    ImVec2 _ImVec2 = ImVec2(ScaleX(10), io.DisplaySize.y - ImGui::GetFontSize() * 0.85);

    char text[128];
    sprintf(text, "\t\tPosition > X: %.4f - Y: %.4f - Z: %.4f", matFromPlayer.pos.X, matFromPlayer.pos.Y, matFromPlayer.pos.Z);

    RenderText(_ImVec2, ImColor(255, 255, 255, 255), false, text, nullptr);
}




void CGUI::RenderVersion()
{
     ImVec2 verpos = ImVec2(ScaleX(10), ScaleY(10));
	RenderText(verpos, ImColor(0xFFFFFFFF), true, "v1.5.2"); 
}



uint32_t g_uiBorderedText = 1;
void CGUI::RenderTextForChatWindow(ImVec2& posCur, ImU32 col, bool bOutline, const char* text_begin, const char* text_end)
{
	int iOffset = pSettings->GetReadOnly().iFontOutline;

	ImColor colOutline = ImColor(IM_COL32_BLACK);
	ImColor colDef = ImColor(col);
	colOutline.Value.w = colDef.Value.w;

	if (bOutline)
	{
		if (g_uiBorderedText)
		{
			posCur.x -= iOffset;
			ImGui::GetBackgroundDrawList()->AddText(posCur, colOutline, text_begin, text_end);
			posCur.x += iOffset;
			// right 
			posCur.x += iOffset;
			ImGui::GetBackgroundDrawList()->AddText(posCur, colOutline, text_begin, text_end);
			posCur.x -= iOffset;
			// above
			posCur.y -= iOffset;
			ImGui::GetBackgroundDrawList()->AddText(posCur, colOutline, text_begin, text_end);
			posCur.y += iOffset;
			// below
			posCur.y += iOffset;
			ImGui::GetBackgroundDrawList()->AddText(posCur, colOutline, text_begin, text_end);
			posCur.y -= iOffset;
		}
		else
		{
			ImColor co(0.0f, 0.0f, 0.0f, 0.4f);
			if (colOutline.Value.w <= 0.4)
			{
				co.Value.w = colOutline.Value.w;
			}
			ImVec2 b(posCur.x + ImGui::CalcTextSize(text_begin, text_end).x, posCur.y + GetFontSize());
			ImGui::GetBackgroundDrawList()->AddRectFilled(posCur, b, co);
		}
	}

	ImGui::GetBackgroundDrawList()->AddText(posCur, col, text_begin, text_end);
}


void CGUI::RenderText(ImVec2& posCur, ImU32 col, bool bOutline, const char* text_begin, const char* text_end)
{
	int iOffset = pSettings->GetReadOnly().iFontOutline;

	if (bOutline)
	{
		if (g_uiBorderedText)
		{
			posCur.x -= iOffset;
			ImGui::GetBackgroundDrawList()->AddText(posCur, ImColor(IM_COL32_BLACK), text_begin, text_end);
			posCur.x += iOffset;
			// right 
			posCur.x += iOffset;
			ImGui::GetBackgroundDrawList()->AddText(posCur, ImColor(IM_COL32_BLACK), text_begin, text_end);
			posCur.x -= iOffset;
			// above
			posCur.y -= iOffset;
			ImGui::GetBackgroundDrawList()->AddText(posCur, ImColor(IM_COL32_BLACK), text_begin, text_end);
			posCur.y += iOffset;
			// below
			posCur.y += iOffset;
			ImGui::GetBackgroundDrawList()->AddText(posCur, ImColor(IM_COL32_BLACK), text_begin, text_end);
			posCur.y -= iOffset;
		}
		else
		{
			ImVec2 b(posCur.x + ImGui::CalcTextSize(text_begin, text_end).x, posCur.y + GetFontSize());
			if (m_pSplashTexture)
			{
				ImColor co(1.0f, 1.0f, 1.0f, 0.4f);
				ImGui::GetBackgroundDrawList()->AddImage((ImTextureID)m_pSplashTexture->raster, posCur, b, ImVec2(0, 0), ImVec2(1, 1), co);
			}
			else
			{
				ImColor co(0.0f, 0.0f, 0.0f, 0.4f);
				ImGui::GetBackgroundDrawList()->AddRectFilled(posCur, b, co);
			}
		}
	}

	ImGui::GetBackgroundDrawList()->AddText(posCur, col, text_begin, text_end);
}


void CGUI::SetHealth(float fhpcar){
   bHealth = static_cast<int>(fhpcar);
}

int CGUI::GetHealth(){
	return 1;//static_cast<int>(pVehicle->GetHealth());
}

void CGUI::SetDoor(int door){
	bDoor = door;
}

void CGUI::SetEngine(int engine){
	bEngine = engine;
}

void CGUI::SetLights(int lights){
	bLights = lights;
}

void CGUI::SetMeliage(float meliage){
	bMeliage = static_cast<int>(meliage);
}

void CGUI::SetEat(float eate){
	eat = static_cast<int>(eate);
}

int CGUI::GetEat(){
	return eat;
}

void CGUI::SetFuel(float fuel){
   m_fuel = static_cast<int>(fuel);
}

