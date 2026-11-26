#pragma once

#include <GL/glew.h>
#include "GLFW/glfw3.h"
#include <glm/glm.hpp>
#include <imgui.h>
#include "ImFileDialog.h"
#include "spherecarving.h"


#define SHADER_DIR (std::string(RESOURCE_DIR) + "/data/shaders").c_str()


class Window {
protected:
	static GLFWwindow* windowPtr;
	static int width, height;
	static float xscale, yscale;

	// Model
	inline static sdf::shape m_sdf_shape = sdf::shape::CAD_1;

	// OpenGL
	inline static GLuint m_sdf_shader = 0;
	inline static GLuint m_carved_shader = 0;
	inline static GLuint m_bound_shader = 0;
	inline static GLuint m_sdfbound_shader = 0;
	inline static GLuint m_sdfbox_shader = 0;
	inline static GLuint m_sdfboundplanes_shader = 0;
	inline static GLuint m_meshdepth_shader = 0;
	inline static GLuint m_meshdebug_shader = 0;

	inline static GLuint m_sdf_vao = 0;
	inline static GLuint m_carved_texture = 0;
	inline static GLuint m_bound_texture = 0;

	// tessellated bound (hull triangles) and its near/far ray distance target
	inline static GLuint m_mesh_vao = 0;
	inline static GLuint m_mesh_vbo = 0;
	inline static GLuint m_mesh_fbo = 0;
	inline static GLuint m_mesh_tex = 0;
	inline static int m_mesh_tex_w = 0;
	inline static int m_mesh_tex_h = 0;
	inline static int m_mesh_vertex_count = 0;
	inline static bool m_mesh_wireframe = false;

  enum class render_mode {SDF, CARVED, BOUND,  SDF_BOUND_PLANES,SDF_BOUND,  MESH,SDF_BOX};
	inline static render_mode m_render_mode = render_mode::SDF;
  inline static const std::array<std::string, 7> m_render_mode_name_list = { "Sdf", "Carved", "Bound", "SDF + Bound (half-spaces)", "Sdf + Bound (mesh)",  "Mesh (debug)", "Sdf + Box"};

	// Orbiter
	struct Orbiter {
		float radius = 4.f;
		float phi = 0.8f;
		float psi = 0.5f;
		glm::vec3 center = glm::vec3(0);
		glm::vec3 up = glm::vec3(0, 0, 1);
		float focal = 0.8f;

		Orbiter() {};
	};
	inline static Orbiter orbiter = Window::Orbiter();

	// Mouse
	inline static glm::ivec2 mouse_last_pos = glm::ivec2(-1);
	inline static bool mouse_pressed = false;

	// Sphere Carving
	inline static SphereCarving m_sc = SphereCarving(m_sdf_shape);

	static void InitGL();
	static void ProcessInputs();
	static void LoadCarvedData();
	static void LoadBoundData();
	static void LoadMeshData();
	static void SetCameraUniforms(GLuint shader);
	static void RenderMeshPass();
	static void RenderMesh();
	static void RenderSDF();
	static void RenderCarved();
	static void RenderBound();
	static void RenderSdfBound();
	static void RenderSdfBox();
	static void RenderSdfBoundPlanes();
	static void Render();

public:
	Window(const char* windowName, int w, int h);
	~Window();

	static bool Exit();
	static void Update();

	static void ReloadShaders();
	static void ResetSphereCarving();

	static bool GetKey(int key);
	static bool GetMousePressed(int mouse);
	static glm::vec2 GetMousePosition();
	static bool MouseOverGUI();

	static int GetWidth();
	static int GetHeight();
	static GLFWwindow* getPointer();

	static void ResetCamera();

	static void GUI();
};
