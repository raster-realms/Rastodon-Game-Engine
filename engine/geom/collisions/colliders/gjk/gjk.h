#ifndef ENGINE_GEOM_GJK_H_
#define ENGINE_GEOM_GJK_H_

#include "../../../../ext.h"
#include "../../../../math.h"

#define GJK_SKIN_WIDTH 1e-4

namespace geom {

	class convex_collider;

	namespace gjk {

		struct support_point {
			math::vec3 v; // WORLD SPACE
			math::vec3 supports[2];

			uint32 uniqueId;
			support_point(uint32 uniqueId = 0);
		};

		class contact_basic_data {
		public:
			geom::convex_collider* colliders[2];

			math::vec3 point; // point is on the surface of A (inside of B if penetration is positive)
			math::vec3 normal; // points from B to A
			math::vec3 tangent; // points from B to A
			float penetration;

			math::vec3 triangle_supports[2][3];
		};

		struct simplex {
		public:
			support_point _simplex[4];
			int num;
			support_point &a;
			support_point &b;
			support_point &c;
			support_point &d;

			simplex();

			void clear();

			void set(support_point a,support_point b,support_point c,support_point d);
			void set(support_point a,support_point b,support_point c);
			void set(support_point a,support_point b);
			void set(support_point a);

			void push(support_point p);
		};

		struct epa_triangle {
			support_point points[3];
			math::vec3 n;

			epa_triangle(const support_point &a, const support_point &b, const support_point &c);
		};

		struct epa_edge {
			support_point points[2];
			epa_edge(const support_point &a,const support_point &b);
		};

		support_point generate_support(
			math::vec3 directionWorld
			, const geom::convex_collider* volumeA
			, const geom::convex_collider* volumeB
			, uint32* uniqueIdCounter
		);

		bool extrapolate_contact_information(
			contact_basic_data* contactData
		);

		bool perform_gjk_intersection_test(
				simplex* inout_simplex
			, contact_basic_data* in_contactData
			, uint32* uniqueIdCounter
		);

		bool perform_epa_manifold_extraction(
				const simplex* in_initialSimplex
			, contact_basic_data* inout_contactData
			, uint32* uniqueIdCounter
		);

	}
}
#endif