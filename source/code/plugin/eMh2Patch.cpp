#include "eMh2Patch.h"
#include "..\..\MemoryMgr.h"

using namespace Memory::VP;

namespace Mh2Patch {

static constexpr float MIN_CAMERA_PITCH = -50.0f;
static constexpr float MAX_CAMERA_PITCH = 60.0f;

// --- game globals (defined in one place) -----------------------------------

float& CGameTime::ms_timeStepSecs = *reinterpret_cast<float*>(0x6ECE68);

bool& CCamera::ms_bUnknownLockCameraSwitch = *reinterpret_cast<bool*>(0x789819);

int32& CCamGlobals::m_nUpdateType = *reinterpret_cast<int32*>(0x76F244);
int32& CCamGlobals::m_nUpdateFramesLeft = *reinterpret_cast<int32*>(0x76F24C);
CVector& CCamGlobals::m_vecCurLookBackPos1 = *reinterpret_cast<CVector*>(0x76F820);
CVector& CCamGlobals::m_vecCurLookBackPos2 = *reinterpret_cast<CVector*>(0x76F830);
CVector& CCamGlobals::m_vecCurLookAtPos = *reinterpret_cast<CVector*>(0x76F840);
bool& CCamGlobals::m_bCamSwitchHack = *reinterpret_cast<bool*>(0x76F4FD);
bool& CCamGlobals::m_bCamSwitchHack2 = *reinterpret_cast<bool*>(0x76F4FE);

// --- small field helpers ---------------------------------------------------

#define MH2_FIELD(_type, _name, _offset) \
	_type& _name = *reinterpret_cast<_type*>(reinterpret_cast<uint8*>(this) + (_offset))

#define MH2_VALUE(_type, _ptr, _offset) \
	(*reinterpret_cast<_type*>(reinterpret_cast<uint8*>(_ptr) + (_offset)))

// --- camera pitch / Y-axis fix (ported from mh2Patch) ----------------------

void CPlayerEx::CalcCameraIdealPosition(CVector* cameraPos, CVector* playerPos,
	CMatrix* cameraMatrix, CMatrix* playerMatrix, CVector* outCameraPos)
{
	(void)cameraPos;
	(void)cameraMatrix;

	MH2_FIELD(CVector2D, m_vecCameraMoveDir, 1184);
	MH2_FIELD(CClump*, m_pClump, 184);

	MH2_FIELD(int32, m_nLookBackState, 1232);
	MH2_FIELD(int32, m_nMovementType, 956);
	MH2_FIELD(int32, m_nWeaponType, 968);
	MH2_FIELD(float, m_fCameraPitch, 4400);
	MH2_FIELD(void*, m_pLockedOnPed, 4500);

	// Process custom camera pitch angle
	static float fCustomCameraPitch = m_fCameraPitch;

	fCustomCameraPitch += m_vecCameraMoveDir.y *
		CGameTime::ms_timeStepSecs * 30.0f;

	if (fCustomCameraPitch > MAX_CAMERA_PITCH)
		fCustomCameraPitch = MAX_CAMERA_PITCH;
	else if (fCustomCameraPitch < MIN_CAMERA_PITCH)
		fCustomCameraPitch = MIN_CAMERA_PITCH;

	// Find camera pos offset vector
	CVector camPosOffset;
	GetPlayerRootOffsetForCameraPositioning(playerPos, playerMatrix, 0);

	if (!CCamera::ms_bUnknownLockCameraSwitch && m_nLookBackState) {

		CCamGlobals::m_nUpdateType = 0;
		CCamGlobals::m_nUpdateFramesLeft = 0;

		if (CCamGlobals::m_bCamSwitchHack && CCamGlobals::m_bCamSwitchHack2)
			camPosOffset = CCamGlobals::m_vecCurLookBackPos1;
		else {
			CCamGlobals::m_bCamSwitchHack = true;
			camPosOffset = CCamGlobals::m_vecCurLookBackPos2;
		}
	}
	else if (m_nMovementType == MOVEMENT_CRAWL ||
		(m_nMovementType == MOVEMENT_AIM && m_pClump && m_pClump->m_pParentFrame)) {

		CVector const* pClumpPos = m_pClump->m_pParentFrame->m_localMatrix.GetPos();

		camPosOffset.x = 0.0f;
		camPosOffset.y = sinf((pClumpPos->x + pClumpPos->z) * 4.0f);
		camPosOffset.y = fabsf(camPosOffset.y / 20.0f);
		camPosOffset.z = -0.001f;
	}
	else
		camPosOffset = CCamGlobals::m_vecCurLookBackPos2;

	// Sync original and custom camera angle
	if (m_nMovementType == MOVEMENT_CLIMBABLE_MOUNT ||
		m_pLockedOnPed || IAmSniping()) {

		fCustomCameraPitch = m_fCameraPitch;
	}
	else {
		CCamGlobals::m_vecCurLookAtPos = CVector::ms_zero;

		if (m_nWeaponType != WEAPON_TYPE_LURE && !IAmSniping())
			ApplyCameraRecoil(fCustomCameraPitch);

		m_fCameraPitch = fCustomCameraPitch;
	}

	// Calc global camera pos
	CMatrix camPitchMatrix;
	camPitchMatrix.SetRotation(CVector::ms_xAxis, fCustomCameraPitch);

	camPosOffset.FastTransformVector(&camPosOffset, &camPitchMatrix);
	camPosOffset.FastTransformVector(&camPosOffset, playerMatrix);

	outCameraPos->FastSum(playerPos, &camPosOffset);
}

void CPlayerEx::ApplyCameraRecoil(float& pitch)
{
	MH2_FIELD(CVector2D, m_vecRecoilDist, 4712);
	MH2_FIELD(float, m_fRecoilTime, 4704);
	MH2_FIELD(float, m_fRecoilTimeLeft, 4708);

	if (m_fRecoilTimeLeft > 0.0f && m_fRecoilTime > 0.0f) {

		float recoilCurr = sinf(DegToRad(90.0f * (1.0f -
			m_fRecoilTimeLeft / m_fRecoilTime)));

		float recoilNext = sinf(DegToRad(90.0f * (1.0f -
			(m_fRecoilTimeLeft - CGameTime::ms_timeStepSecs) / m_fRecoilTime)));

		float recoilAmount;

		if (recoilNext < 0.5f)
			recoilAmount = recoilNext - recoilCurr;
		else if (recoilCurr >= 0.5f)
			recoilAmount = recoilCurr - recoilNext;
		else
			recoilAmount = 1.0f - recoilCurr - recoilNext;

		pitch += recoilAmount * m_vecRecoilDist.x;
	}
}

// --- execution decals fix (ported from mh2Patch) ---------------------------

void CPlayerEx::UpdateWiiExecution()
{
	MH2_FIELD(CPedBodyAnimFSM*, m_pBodyAnimFSM, 700);

	MH2_FIELD(uint32, m_numDecalsSplatter, 4436);
	MH2_FIELD(uint32, m_numDecalsVictim, 4432);
	MH2_FIELD(void*, m_pExecuteVictim, 4420);

	MH2_FIELD(uint32, m_nSpecialExecType, 4472);
	MH2_FIELD(uint32, m_nExecutingStage, 4372);
	MH2_FIELD(bool, m_bIsExecuting, 4358);

	if (CMhGlobalData::InteractiveExecModeOn()) {
		UpdateWiiExecutionOriginal();
		return;
	}

	// Bail out safely instead of dereferencing garbage if the execution state
	// has not been fully populated yet.
	if (!m_pExecuteVictim || !m_pBodyAnimFSM)
		return;

	CWiiExecutionMap* pExecMap = CWiiExecutionMap::GetInstance();
	CharacterDamageManager* pCharDamage = CharacterDamageManager::GetInstance();

	if (!pExecMap || !pCharDamage)
		return;

	// Find execution anim class id
	int32 execId;

	void* pEnvExecutor = MH2_VALUE(void*, m_pExecuteVictim, 4160);

	if (pEnvExecutor) {
		execId = MH2_VALUE(int32, pEnvExecutor, 444) +
			EXEC_ANIM_ENVIRONMENTAL_LIQUID_NITROGEN;
	}
	else {
		CCharacter* pVictim = reinterpret_cast<CCharacter*>(m_pExecuteVictim);
		CWeaponCollectable* pWeapon = pVictim->GetUsedCollectable();

		if (!pWeapon)
			return;

		execId = pWeapon->GetExecuteAnimClass();
	}

	if (execId < 0 || execId >= EXEC_UNDEFINED)
		return;

	// Find execution stage
	int32 execStage = GetExecuteStage();

	if (m_bIsExecuting)
		execStage = m_nExecutingStage;

	// RED_EXEC_JUMP == 2
	if (m_nSpecialExecType == 2)
		execStage = EXEC_STAGE_JUMP;

	if (execStage < 0 || execStage > EXEC_STAGE_JUMP)
		return;

	// Add decals
	CAnimBlendAssociation* pAnimAssoc = m_pBodyAnimFSM->GetAnimAssociation();

	if (!pAnimAssoc)
		return;

	uint32 numDecals;
	CExecutionDecal* pDecal;

	numDecals = pExecMap->m_aVictimDecalsCount[execId][execStage];
	pDecal = &pExecMap->m_aVictimDecals[execId][execStage][m_numDecalsVictim];

	for (uint32 i = m_numDecalsVictim; i < numDecals; ++i) {
		if (pDecal->m_fTime > pAnimAssoc->m_fCurrentTime)
			break;

		pCharDamage->AddDecal(reinterpret_cast<CEntity*>(m_pExecuteVictim),
			pDecal->m_fPosX, pDecal->m_fPosY, pDecal->m_TextureName, 0);

		++m_numDecalsVictim;
		++pDecal;
	}

	numDecals = pExecMap->m_aSplatterDecalsCount[execId][execStage];
	pDecal = &pExecMap->m_aSplatterDecals[execId][execStage][m_numDecalsSplatter];

	for (uint32 i = m_numDecalsSplatter; i < numDecals; ++i) {
		if (pDecal->m_fTime > pAnimAssoc->m_fCurrentTime)
			break;

		pCharDamage->AddDecal(reinterpret_cast<CEntity*>(this),
			pDecal->m_fPosX, pDecal->m_fPosY, pDecal->m_TextureName, 0);

		++m_numDecalsSplatter;
		++pDecal;
	}
}

// --- installation ----------------------------------------------------------

void InitCameraPitchFix()
{
	Patch<float>(0x6CE0DC, 0.0f);
	Patch<float>(0x6CE0E0, 0.0f);
	Patch<float>(0x699188, MIN_CAMERA_PITCH);
	Patch<float>(0x69918C, MAX_CAMERA_PITCH);
	InjectHook(0x5B0510, &CPlayerEx::CalcCameraIdealPosition);
}

void InitExecutionDecalsFix()
{
	InjectHook(0x5AD857, &CPlayerEx::UpdateWiiExecution);
}

} // namespace Mh2Patch
