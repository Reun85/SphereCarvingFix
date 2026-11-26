#include <glm/glm.hpp>
#include <vector>

namespace geo {

	struct HullMesh {
		std::vector<glm::vec3> vertices;
		std::vector<glm::ivec3> faces; // outward-oriented triangles
	};


	bool sphere_inclusion_check(const glm::vec4& s, const glm::vec3& p);
	bool sphere_intersection_check(const glm::vec4& sA, const glm::vec4& sB);
	bool sphere_intersection(const glm::vec4& sA, const glm::vec4& sB, const glm::vec4& sC, glm::vec3& p1, glm::vec3& p2);
	HullMesh convex_hull_mesh(const std::vector<glm::vec3>& pointset);
	std::vector<glm::vec4> convex_hull(const std::vector<glm::vec3>& pointset);

}