#include "mh2Math.h"

namespace Mh2Patch {

CVector CVector::ms_xAxis(1.0f, 0.0f, 0.0f);
CVector CVector::ms_yAxis(0.0f, 1.0f, 0.0f);
CVector CVector::ms_zAxis(0.0f, 0.0f, 1.0f);
CVector CVector::ms_zero;

float CVector2D::Magnitude() const
{
	return sqrtf(x * x + y * y);
}

CVector2D& CVector2D::Normalize()
{
	float mag = Magnitude();

	if (mag > VECTOR_MIN_FLOAT)
		x /= mag, y /= mag;

	return *this;
}

bool CVector2D::IsZeroLength() const
{
	return VECTOR_MIN_FLOAT >= fabsf(x) && VECTOR_MIN_FLOAT >= fabsf(y);
}

float CVector::Magnitude() const
{
	return sqrtf(x * x + y * y + z * z);
}

CVector& CVector::Normalize()
{
	float mag = Magnitude();

	if (mag > VECTOR_MIN_FLOAT)
		x /= mag, y /= mag, z /= mag;

	return *this;
}

bool CVector::IsZeroLength() const
{
	return VECTOR_MIN_FLOAT >= fabsf(x) && VECTOR_MIN_FLOAT >= fabsf(y) &&
		VECTOR_MIN_FLOAT >= fabsf(z);
}

CVector& CVector::operator=(CVector const& other)
{
	x = other.x; y = other.y, z = other.z;
	return *this;
}

CVector& CVector::operator+=(CVector const& other)
{
	x += other.x; y += other.y, z += other.z;
	return *this;
}

CVector& CVector::operator-=(CVector const& other)
{
	x -= other.x; y -= other.y, z -= other.z;
	return *this;
}

CVector& CVector::operator*=(float scalar)
{
	x *= scalar; y *= scalar, z *= scalar;
	return *this;
}

CVector& CVector::operator/=(float scalar)
{
	x /= scalar; y /= scalar, z /= scalar;
	return *this;
}

CVector operator+(CVector const& lhs, CVector const& rhs)
{
	return CVector(lhs.x + rhs.x, lhs.y + rhs.y, lhs.z + rhs.z);
}

CVector operator-(CVector const& lhs, CVector const& rhs)
{
	return CVector(lhs.x - rhs.x, lhs.y - rhs.y, lhs.z - rhs.z);
}

CVector operator*(CVector const& lhs, float rhs)
{
	return CVector(lhs.x * rhs, lhs.y * rhs, lhs.z * rhs);
}

CVector operator*(float lhs, CVector const& rhs)
{
	return CVector(lhs * rhs.x, lhs * rhs.y, lhs * rhs.z);
}

CVector operator/(CVector const& lhs, float rhs)
{
	return CVector(lhs.x / rhs, lhs.y / rhs, lhs.z / rhs);
}

void CVector::FastSum(CVector const* vec1, CVector const* vec2)
{
	x = vec1->x + vec2->x;
	y = vec1->y + vec2->y;
	z = vec1->z + vec2->z;
}

void CVector::FastTransformVector(CVector const* vec, CMatrix const* mtx)
{
	CVector result(
		vec->x * mtx->m11 + vec->y * mtx->m21 + vec->z * mtx->m31,
		vec->x * mtx->m12 + vec->y * mtx->m22 + vec->z * mtx->m32,
		vec->x * mtx->m13 + vec->y * mtx->m23 + vec->z * mtx->m33
	);

	*this = result;
}

void CQuaternion::Set(CVector const& axis, float eulerAngle)
{
	float angleDeg = eulerAngle * fPi / 360.0f;
	float angleSin = sinf(angleDeg);

	qx = axis.x * angleSin;
	qy = axis.y * angleSin;
	qz = axis.z * angleSin;
	qw = cosf(angleDeg);
}

void CMatrix::SetIdentity()
{
	m11 = 1.0f, m12 = 0.0f, m13 = 0.0f, m14 = 0.0f;
	m21 = 0.0f, m22 = 1.0f, m23 = 0.0f, m24 = 0.0f;
	m31 = 0.0f, m32 = 0.0f, m33 = 1.0f, m34 = 0.0f;
	m41 = 0.0f, m42 = 0.0f, m43 = 0.0f, m44 = 1.0f;
}

void CMatrix::SetRotation(CVector const& axis, float eulerAngle)
{
	CQuaternion quat;

	quat.Set(axis, eulerAngle);
	SetQuaternion(quat);

	m41 = 0.0f, m42 = 0.0f, m43 = 0.0f;
}

void CMatrix::SetQuaternion(CQuaternion const& quat)
{
	float tmp1, tmp2, tmp3;

	tmp1 = quat.qx * quat.qx;
	tmp2 = quat.qy * quat.qy;
	tmp3 = quat.qz * quat.qz;

	m11 = 1.0f - 2.0f * (tmp2 + tmp3);
	m22 = 1.0f - 2.0f * (tmp1 + tmp3);
	m33 = 1.0f - 2.0f * (tmp1 + tmp2);

	tmp1 = quat.qx * quat.qy;
	tmp2 = quat.qz * quat.qw;
	m12 = 2.0f * (tmp1 + tmp2);
	m21 = 2.0f * (tmp1 - tmp2);

	tmp1 = quat.qx * quat.qz;
	tmp2 = quat.qy * quat.qw;
	m13 = 2.0f * (tmp1 - tmp2);
	m31 = 2.0f * (tmp1 + tmp2);

	tmp1 = quat.qy * quat.qz;
	tmp2 = quat.qx * quat.qw;
	m23 = 2.0f * (tmp1 + tmp2);
	m32 = 2.0f * (tmp1 - tmp2);

	m14 = 0.0f, m24 = 0.0f, m34 = 0.0f, m44 = 1.0f;
}

} // namespace Mh2Patch
