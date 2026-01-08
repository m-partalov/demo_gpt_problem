#ifndef SURF_DECOMPOSITION_H_INCLUDED
#define SURF_DECOMPOSITION_H_INCLUDED

#include "surf_defs.h"
#include "surf_quaternion.h"
#include "surf_math.h"

NAMESPACE_SURF

	struct surf_decomposition
	{
		surf_decomposition() {}
		explicit surf_decomposition(const surf_matrix4x4 & from)
		{
			m_rotate.decompose(from);

			m_translate.x = from.matrix[12];
			m_translate.y = from.matrix[13];
			m_translate.z = from.matrix[14];
		}

		const surf_vector3 & translate() const { return m_translate; }
		const surf_quaternion & rotate() const { return m_rotate; }

		surf_matrix4x4 transform() const
		{
			return surf_matrix4x4::translate(m_translate) *
					m_rotate.to_matrix4x4();
		}

		static surf_matrix4x4 mix(const surf_decomposition & x, const surf_decomposition & y, surf_val a)
		{
			surf_vector3 translate(math::core::mix(x.m_translate.x, y.m_translate.x, a),
								   math::core::mix(x.m_translate.y, y.m_translate.y, a),
								   math::core::mix(x.m_translate.z, y.m_translate.z, a));

			surf_quaternion rotate = surf_quaternion::slerp(x.m_rotate, y.m_rotate, a);
			return surf_matrix4x4::translate(translate) * rotate.to_matrix4x4();
		}

	private:

		surf_vector3 m_translate;
		surf_quaternion m_rotate;
	};

END_NAMESPACE_SURF

#endif /* SURF_DECOMPOSITION_H_INCLUDED */
