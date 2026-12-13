#pragma once

// Minimal, self-contained math / game types used by the features ported from
// MAJEST1C_R3's mh2Patch (https://github.com/majesticR3/mh2Patch).
//
// Everything lives in the Mh2Patch namespace so it can never collide with the
// older (3 float) CVector that the rest of PluginMH2 uses.

#include <cstdint>
#include <cmath>

namespace Mh2Patch {

typedef std::int8_t   int8;
typedef std::uint8_t  uint8;
typedef std::int16_t  int16;
typedef std::uint16_t uint16;
typedef std::int32_t  int32;
typedef std::uint32_t uint32;
typedef std::int64_t  int64;
typedef std::uint64_t uint64;

constexpr float fPi = 3.14159265359f;
constexpr float VECTOR_MIN_FLOAT = 0.00001f;

inline float DegToRad(float angle) { return angle * fPi / 180.0f; }

struct Link {
	Link* next;
	Link* prev;
};

struct LinkList : Link {};

class CVector2D {
public:
	float x, y;

	CVector2D() : x(0.0f), y(0.0f) {}
	CVector2D(float x, float y) : x(x), y(y) {}

	float      Magnitude() const;
	CVector2D& Normalize();
	bool       IsZeroLength() const;
};

class __declspec(align(16)) CVector {
public:
	float x, y, z, w;

	static CVector ms_xAxis;
	static CVector ms_yAxis;
	static CVector ms_zAxis;
	static CVector ms_zero;

	CVector() : x(0.0f), y(0.0f), z(0.0f), w(0.0f) {}
	CVector(float x, float y, float z) : x(x), y(y), z(z), w(0.0f) {}

	float    Magnitude() const;
	CVector& Normalize();
	bool     IsZeroLength() const;

	CVector& operator=(CVector const& other);
	CVector& operator+=(CVector const& other);
	CVector& operator-=(CVector const& other);
	CVector& operator*=(float scalar);
	CVector& operator/=(float scalar);

	void FastSum(CVector const* vec1, CVector const* vec2);
	void FastTransformVector(CVector const* vec, class CMatrix const* mtx);
};

CVector operator+(CVector const& lhs, CVector const& rhs);
CVector operator-(CVector const& lhs, CVector const& rhs);
CVector operator*(CVector const& lhs, float rhs);
CVector operator*(float lhs, CVector const& rhs);
CVector operator/(CVector const& lhs, float rhs);

class CQuaternion {
private:
	float qx, qy, qz, qw;

	friend class CMatrix;

public:
	CQuaternion() : qx(0.0f), qy(0.0f), qz(0.0f), qw(0.0f) {}
	CQuaternion(float qx, float qy, float qz, float qw) : qx(qx), qy(qy), qz(qz), qw(qw) {}

	void Set(CVector const& axis, float eulerAngle);
};

class __declspec(align(16)) CMatrix {
private:
	union {
		float m[4][4];

		struct {
			float m11, m12, m13, m14;
			float m21, m22, m23, m24;
			float m31, m32, m33, m34;
			float m41, m42, m43, m44;
		};

		struct {
			CVector right, up, view, pos;
		};
	};

	friend class CVector;
	friend class CQuaternion;

public:
	CMatrix()
		: m11(0.0f), m12(0.0f), m13(0.0f), m14(0.0f)
		, m21(0.0f), m22(0.0f), m23(0.0f), m24(0.0f)
		, m31(0.0f), m32(0.0f), m33(0.0f), m34(0.0f)
		, m41(0.0f), m42(0.0f), m43(0.0f), m44(1.0f) {}

	CVector const* GetRight() const { return &right; }
	CVector const* GetUp() const { return &up; }
	CVector const* GetView() const { return &view; }
	CVector const* GetPos() const { return &pos; }

	void SetIdentity();
	void SetRotation(CVector const& axis, float eulerAngle);
	void SetQuaternion(CQuaternion const& quat);
};

// Forward declarations for game types that are only used through pointers.
class CAnimHierarchy;
class CWorld;
class CEntity;
class CAnimBlendClumpData;

class __declspec(align(16)) CFrame {
public:
	void*           m_pReserved;
	CFrame*         m_pNext;
	CFrame*         m_pParent;
	CFrame*         m_pRoot;
	CFrame*         m_pChild;
	CAnimHierarchy* m_pAnimHier;

	char            m_name[32];

	bool            m_bDirty;

	CMatrix         m_localMatrix;
	CMatrix         m_worldMatrix;
};

class CClump {
public:
	CFrame*             m_pParentFrame;
	CWorld*             m_pParentWorld;
	CEntity*            m_pParentEntity;
	CAnimBlendClumpData* m_pAnimData;
	CAnimHierarchy*     m_pAnimHier;
	LinkList            m_atomicList;
};

class CAnimBlendAssociation {
private:
	void* vfTable;

public:
	Link                  m_inClumpDataLink;
	class CAnimBlendNode* m_pNodeArray;
	class CAnimBlendHierarchy* m_pAnimHier;
	float                 __float14;
	float                 m_fBlendAmount;
	float                 __float1C;
	float                 m_fCurrentTime;
	uint8                 __gap24[4];
	float                 m_fSpeed;
	int16                 m_numNodes;
	uint16                m_flags;
	float                 __float30;

	CAnimBlendAssociation* (*m_pFinishCallBack)(CAnimBlendAssociation*, void*);
	void*                  m_pFinishCallBackData;

	uint32                m_numActiveSFXEvents;
};

} // namespace Mh2Patch
