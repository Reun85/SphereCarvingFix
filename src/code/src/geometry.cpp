#include "geometry.h"
#define CONVHULL_3D_ENABLE
#define CONVHULL_3D_USE_SINGLE_PRECISION
#include "convhull_3d.h"

#include <iostream>

bool geo::sphere_inclusion_check(const glm::vec4& s, const glm::vec3& p) {
	return glm::length(p - glm::vec3(s)) <= s.w;
}

bool geo::sphere_intersection_check(const glm::vec4& sA, const glm::vec4& sB) {
	float d = glm::length(glm::vec3(sA) - glm::vec3(sB));
	return (d < sA.w + sB.w) && (d > std::abs(sA.w - sB.w));
}

bool geo::sphere_intersection(const glm::vec4& sA, const glm::vec4& sB, const glm::vec4& sC, glm::vec3& p1, glm::vec3& p2) {
	// centers
	glm::vec3 A = sA;
	glm::vec3 B = sB;
	glm::vec3 C = sC;

	// compute relevant local frame
	glm::vec3 ez = glm::normalize(glm::cross(B - A, C - A));
	glm::vec3 ex = glm::normalize(B - A);
	glm::vec3 ey = glm::cross(ez, ex);

	// compute intersection in the local frame
	float a = glm::length(B - A);
	float b = glm::dot(C - A, ex);
	float c = glm::dot(C - A, ey);

	float x = (sA.w * sA.w - sB.w * sB.w + a * a) / (2.f * a);
	float y = (sB.w * sB.w - sC.w * sC.w - (x - a) * (x - a) + (x - b) * (x - b) + c * c) / (2.f * c);
	float z2 = sA.w * sA.w - x * x - y * y;

	if (z2 < 0.f) return false;

	float z = std::sqrt(z2);

	// return in global frame
	p1 = A + x * ex + y * ey + z * ez;
	p2 = A + x * ex + y * ey - z * ez;
	return true;
}

geo::HullMesh geo::convex_hull_mesh(const std::vector<glm::vec3>& pointset) {

	HullMesh mesh;
	if (pointset.size() < 4) return mesh;

	srand(0);

	std::vector<ch_vertex> vertices;
	vertices.resize(pointset.size());
	mesh.vertices.resize(pointset.size());
	glm::vec3 centroid(0.f);
	for (int i = 0; i < pointset.size(); i++) {

		vertices[i].x = pointset[i].x + float(rand()) / float(RAND_MAX) * 0.02f - 0.01f;
		vertices[i].y = pointset[i].y + float(rand()) / float(RAND_MAX) * 0.02f - 0.01f;
		vertices[i].z = pointset[i].z + float(rand()) / float(RAND_MAX) * 0.02f - 0.01f;
		mesh.vertices[i] = glm::vec3(vertices[i].x, vertices[i].y, vertices[i].z);
		centroid += mesh.vertices[i];
	}
	centroid /= float(pointset.size());

	int* faces = nullptr;
	int nb_faces = 0;
	convhull_3d_build(vertices.data(), int(vertices.size()), &faces, &nb_faces);

	for (int i = 0; i < nb_faces; i++) {
		glm::ivec3 f(faces[3 * i], faces[3 * i + 1], faces[3 * i + 2]);
		const glm::vec3& A = mesh.vertices[f.x];
		const glm::vec3& B = mesh.vertices[f.y];
		const glm::vec3& C = mesh.vertices[f.z];

		glm::vec3 c = glm::cross(B - A, C - A);
		if (glm::length(c) < 1e-9f) continue; // degenerate
		// hull is convex: orient the normal away from the interior
		if (glm::dot(c, A - centroid) < 0.f) std::swap(f.y, f.z);
		mesh.faces.push_back(f);
	}

	free(faces);

	return mesh;
}

std::vector<glm::vec4> geo::convex_hull(const std::vector<glm::vec3>& pointset) {

	HullMesh mesh = convex_hull_mesh(pointset);

	std::vector<glm::vec4> hplanes;
	for (const glm::ivec3& f : mesh.faces) {
		const glm::vec3& A = mesh.vertices[f.x];
		const glm::vec3& B = mesh.vertices[f.y];
		const glm::vec3& C = mesh.vertices[f.z];

		glm::vec3 n = glm::normalize(glm::cross(B - A, C - A));
		hplanes.push_back(glm::vec4(n, glm::dot(A, n)));
	}

	return hplanes;
}
