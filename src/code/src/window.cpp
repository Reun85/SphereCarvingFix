#include "window.h"
#include <iostream>
#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>
#include <gl_tools.h>
#include <set>
#include "ImFileDialog.h"
#define _USE_MATH_DEFINES
#include <math.h>


void GLAPIENTRY MessageCallback([[maybe_unused]] GLenum source,
	GLenum type,
	[[maybe_unused]] GLuint id,
	GLenum severity,
	[[maybe_unused]] GLsizei length,
	const GLchar* message,
	[[maybe_unused]] const void* userParam) {

	static std::set<std::string> log;
	if (log.insert(message).second == false)
		// le message a deja ete affiche, pas la peine de recommencer 60 fois par seconde.
		return;

	if (severity == GL_DEBUG_SEVERITY_HIGH) {
		printf("[openGL error]\n%s\n", message);
	}
	else if (severity == GL_DEBUG_SEVERITY_MEDIUM) {
		printf("[openGL warning]\n%s\n", message);
	}
	else {
		//printf("[openGL message]\n%s\n", message);
	}
}

GLFWwindow* Window::windowPtr = nullptr;
int Window::width = 0;
int Window::height = 0;
float Window::xscale = 1.f;
float Window::yscale = 1.f;

Window::Window(const char* windowName, int w, int h) {
	Window::windowPtr = nullptr;
	
	// Window
	Window::width = w;
	Window::height = h;
	
	if (!glfwInit()) {
		std::cerr << "GLFW failed to initialize" << std::endl;
		glfwTerminate();
		return;
	}
	
	GLFWmonitor* monitor = glfwGetPrimaryMonitor();
	if (!monitor) {
		std::cerr << "GLFW failed to get primary monitor" << std::endl;
		glfwTerminate();
		return;
	}
	
	const GLFWvidmode* mode = glfwGetVideoMode(monitor);
	Window::width = Window::width <= 0 ? mode->width : Window::width;
	Window::height = Window::height <= 0 ? mode->height : Window::height;
	glfwGetMonitorContentScale(monitor, &Window::xscale, &Window::yscale);
	Window::width *= Window::xscale;
	Window::height *= Window::yscale;

	//glfwDefaultWindowHints();
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
	/*
	glfwWindowHint(GLFW_MAXIMIZED, GLFW_TRUE);
	glfwWindowHint(GLFW_SAMPLES, 4);
	*/
	Window::windowPtr = glfwCreateWindow(Window::width, Window::height, windowName, NULL, NULL);
	if (Window::windowPtr == NULL)
	{
		std::cout << "GLFW failed to create window" << std::endl;
		glfwTerminate();
		return;
	}
	glfwMakeContextCurrent(Window::windowPtr);
	glfwSetWindowSizeCallback(Window::windowPtr, [](GLFWwindow* win, int w, int h) {
		Window::width = int(w * Window::xscale);
		Window::height = int(h * Window::yscale);
		glViewport(0, 0, Window::width, Window::height);
	});
	glfwSetInputMode(Window::windowPtr, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
	
	// OpenGL
	glewInit();
	glEnable(GL_DEPTH_TEST);
	GLenum err = glGetError();
	if (err != GL_NO_ERROR)
	{
		std::cout << "OpenGL failed to initialize" << std::endl;
		glfwTerminate();
		return;
	}
	glEnable(GL_DEBUG_OUTPUT);
	//glDebugMessageCallback(MessageCallback, 0);
	
	// Dear ImGui
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGui::StyleColorsDark();
	ImGui_ImplGlfw_InitForOpenGL(Window::windowPtr, true);
	ImGui_ImplOpenGL3_Init("#version 330");
	
	// ImFileDialog requires you to set the CreateTexture and DeleteTexture
	ifd::FileDialog::Instance().CreateTexture = [](uint8_t* data, int w, int h, char fmt) -> void* {
		GLuint tex;
		
		glGenTextures(1, &tex);
		glBindTexture(GL_TEXTURE_2D, tex);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, (fmt == 0) ? GL_BGRA : GL_RGBA, GL_UNSIGNED_BYTE, data);
		glGenerateMipmap(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, 0);
		
		return (void*)tex;
	};
	ifd::FileDialog::Instance().DeleteTexture = [](void* tex) {
		GLuint texID = (GLuint)((uintptr_t)tex);
		glDeleteTextures(1, &texID);
	};
	
	
	glfwGetFramebufferSize(Window::windowPtr, &Window::width, &Window::height);
	glViewport(0, 0, Window::width, Window::height);
	
	// vsync disabled
	glfwSwapInterval(0);
	
	std::cout << "OpenGL device information: Vendor: " << (const char*)glGetString(GL_VENDOR) << std::endl;
	std::cout << "OpenGL device information: Renderer: " << (const char*)glGetString(GL_RENDERER) << std::endl;
	std::cout << "Dear ImGui: " << ImGui::GetVersion() << std::endl;
	
	// glfw callbacks
	glfwSetScrollCallback(Window::windowPtr, [](GLFWwindow* win, double xoffset, double yoffset) {
		Window::orbiter.radius -= 0.9f * float(yoffset);
		Window::orbiter.radius = std::clamp(Window::orbiter.radius, 0.1f, 30.f);
	});
	
	glfwSetKeyCallback(Window::windowPtr, [](GLFWwindow* window, int key, int scancode, int action, int mods) {
		if (key == GLFW_KEY_R && action == GLFW_PRESS) {
			Window::ReloadShaders();
		}
	});
	
	// setup opengl
	InitGL();
}

Window::~Window()
{
	glDeleteVertexArrays(1, &m_sdf_vao);
	glDeleteTextures(1, &m_carved_texture);
	glDeleteTextures(1, &m_bound_texture);
	glDeleteVertexArrays(1, &m_mesh_vao);
	glDeleteBuffers(1, &m_mesh_vbo);
	glDeleteFramebuffers(1, &m_mesh_fbo);
	glDeleteTextures(1, &m_mesh_tex);
	glDeleteProgram(m_meshdepth_shader);
	glDeleteProgram(m_meshdebug_shader);

	glDeleteProgram(m_sdf_shader);
	glDeleteProgram(m_carved_shader);
	glDeleteProgram(m_bound_shader);
	glDeleteProgram(m_sdfbound_shader);
	glDeleteProgram(m_sdfbox_shader);
	glDeleteProgram(m_sdfboundplanes_shader);

	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext();
	glfwTerminate();
}

void Window::InitGL() {

	ReloadShaders();

	glGenVertexArrays(1, &m_sdf_vao);
	glGenTextures(1, &m_carved_texture);
	glGenTextures(1, &m_bound_texture);

	glGenVertexArrays(1, &m_mesh_vao);
	glGenBuffers(1, &m_mesh_vbo);
	glBindVertexArray(m_mesh_vao);
	glBindBuffer(GL_ARRAY_BUFFER, m_mesh_vbo);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void*)(3 * sizeof(float)));
	glBindVertexArray(0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);

	glGenFramebuffers(1, &m_mesh_fbo);
	glGenTextures(1, &m_mesh_tex);

	ResetSphereCarving();

}


void Window::ReloadShaders() {
	std::string v_filename = std::string(RESOURCE_DIR) + "/data/shaders/sdf.vert.glsl";
	std::string f_filename = std::string(RESOURCE_DIR) + "/data/shaders/sdf.frag.glsl";
	m_sdf_shader = gl_tools::compile_shaders(v_filename, f_filename, sdf::glsl_txt(m_sdf_shape));

	std::string f_filename_carved = std::string(RESOURCE_DIR) + "/data/shaders/carved.frag.glsl";
	m_carved_shader = gl_tools::compile_shaders(v_filename, f_filename_carved, "");

	std::string f_filename_bound = std::string(RESOURCE_DIR) + "/data/shaders/bound.frag.glsl";
	m_bound_shader = gl_tools::compile_shaders(v_filename, f_filename_bound, "");

	std::string f_filename_sdfbound = std::string(RESOURCE_DIR) + "/data/shaders/sdfbound.frag.glsl";
	m_sdfbound_shader = gl_tools::compile_shaders(v_filename, f_filename_sdfbound, sdf::glsl_txt(m_sdf_shape));

	std::string f_filename_sdfbox = std::string(RESOURCE_DIR) + "/data/shaders/sdfbox.frag.glsl";
	m_sdfbox_shader = gl_tools::compile_shaders(v_filename, f_filename_sdfbox, sdf::glsl_txt(m_sdf_shape));

	std::string f_filename_sdfboundplanes = std::string(RESOURCE_DIR) + "/data/shaders/sdfboundplanes.frag.glsl";
	m_sdfboundplanes_shader = gl_tools::compile_shaders(v_filename, f_filename_sdfboundplanes, sdf::glsl_txt(m_sdf_shape));

	std::string v_filename_mesh = std::string(RESOURCE_DIR) + "/data/shaders/mesh.vert.glsl";
	m_meshdepth_shader = gl_tools::compile_shaders(v_filename_mesh, std::string(RESOURCE_DIR) + "/data/shaders/meshdepth.frag.glsl", "");
	m_meshdebug_shader = gl_tools::compile_shaders(v_filename_mesh, std::string(RESOURCE_DIR) + "/data/shaders/meshdebug.frag.glsl", "");
}

void Window::ResetSphereCarving() {
	m_sc = SphereCarving(m_sdf_shape);
	m_sc.Iterate();
	LoadCarvedData();
	LoadBoundData();
	LoadMeshData();
}

void Window::ProcessInputs() {
	// MOUSE MOVEMENT TO ORBITER MOVEMENT
	if (MouseOverGUI()) return;
	if (glfwGetMouseButton(windowPtr, GLFW_MOUSE_BUTTON_1)) {
		double x, y;
		glfwGetCursorPos(windowPtr, &x, &y);
		glm::ivec2 current_pos = glm::ivec2(int(x), int(y));

		if (mouse_pressed) {
			glm::ivec2 delta_pos = current_pos - mouse_last_pos;
			Window::orbiter.phi -= 0.01f * float(delta_pos[0]);
			Window::orbiter.phi += 2.f * float(M_PI);
			Window::orbiter.phi -= int(Window::orbiter.phi / (2.f * float(M_PI))) * 2.f * float(M_PI);
			Window::orbiter.psi += 0.01f * float(delta_pos[1]);
			Window::orbiter.psi = std::clamp(Window::orbiter.psi, -0.48f * float(M_PI), 0.48f * float(M_PI));
		}
		
		mouse_pressed = true;
		mouse_last_pos = current_pos;
	}
	else {
		mouse_pressed = false;
	}
}

bool Window::MouseOverGUI() {
	if (!ImGui::GetCurrentContext())
		return false;
	return ImGui::IsWindowFocused(ImGuiFocusedFlags_AnyWindow)
		|| ImGui::IsWindowHovered(ImGuiHoveredFlags_AnyWindow)
		|| ImGui::IsAnyItemHovered();
}

void Window::LoadCarvedData() {
	//glNamedBufferData(m_carved_buffer, m_sc.GetSpheresetSize() * sizeof(glm::vec4), m_sc.GetSphereData(), GL_STATIC_READ);

	glBindTexture(GL_TEXTURE_2D, m_carved_texture);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, m_sc.GetSpheresetSize(), 1, 0, GL_RGBA, GL_FLOAT, m_sc.GetSphereData());

}

void Window::LoadBoundData() {
	//glNamedBufferData(m_bound_buffer, m_sc.GetConvexHullSize() * sizeof(glm::vec4), m_sc.GetConvexHullData(), GL_STATIC_READ);

	glBindTexture(GL_TEXTURE_2D, m_bound_texture);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, m_sc.GetConvexHullSize(), 1, 0, GL_RGBA, GL_FLOAT, m_sc.GetConvexHullData());
}

void Window::LoadMeshData() {
	glBindBuffer(GL_ARRAY_BUFFER, m_mesh_vbo);
	glBufferData(GL_ARRAY_BUFFER, m_sc.GetHullTriangleBytes(), m_sc.GetHullTriangleData(), GL_STATIC_DRAW);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	m_mesh_vertex_count = 3 * m_sc.GetHullTriangleCount();
}

void Window::SetCameraUniforms(GLuint shader) {
	glUniform2i(glGetUniformLocation(shader, "uResolution"), Window::width, Window::height);
	glUniform3f(glGetUniformLocation(shader, "center"), Window::orbiter.center[0], Window::orbiter.center[1], Window::orbiter.center[2]);
	glm::vec3 eye = std::cos(Window::orbiter.psi) * glm::vec3(std::cos(Window::orbiter.phi), std::sin(Window::orbiter.phi), 0.f) + glm::vec3(0.f, 0.f, std::sin(Window::orbiter.psi));
	eye = Window::orbiter.radius * normalize(eye);
	glUniform3f(glGetUniformLocation(shader, "eye"), eye[0], eye[1], eye[2]);
	glUniform1f(glGetUniformLocation(shader, "focal"), Window::orbiter.focal);
	glUniform3f(glGetUniformLocation(shader, "up"), Window::orbiter.up[0], Window::orbiter.up[1], Window::orbiter.up[2]);
}

// Rasterizes the hull triangles into m_mesh_tex: R = t_near, G = -t_far (see meshdepth.frag.glsl)
void Window::RenderMeshPass() {
	if (m_mesh_tex_w != Window::width || m_mesh_tex_h != Window::height) {
		glBindTexture(GL_TEXTURE_2D, m_mesh_tex);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RG32F, Window::width, Window::height, 0, GL_RG, GL_FLOAT, nullptr);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glBindFramebuffer(GL_FRAMEBUFFER, m_mesh_fbo);
		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, m_mesh_tex, 0);
		m_mesh_tex_w = Window::width;
		m_mesh_tex_h = Window::height;
	}

	glBindFramebuffer(GL_FRAMEBUFFER, m_mesh_fbo);
	glViewport(0, 0, Window::width, Window::height);
	glClearColor(1e30f, 1e30f, 0.f, 0.f);
	glClear(GL_COLOR_BUFFER_BIT);

	glDisable(GL_DEPTH_TEST);
	glDisable(GL_CULL_FACE);
	glEnable(GL_BLEND);
	glBlendEquation(GL_MIN);

	glUseProgram(m_meshdepth_shader);
	SetCameraUniforms(m_meshdepth_shader);
	glBindVertexArray(m_mesh_vao);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glDrawArrays(GL_TRIANGLES, 0, m_mesh_vertex_count);
	glBindVertexArray(0);
	glUseProgram(0);

	glBlendEquation(GL_FUNC_ADD);
	glDisable(GL_BLEND);
	glEnable(GL_DEPTH_TEST);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glViewport(0, 0, Window::width, Window::height);
}

void Window::RenderMesh() {
	glClearColor(0.3f, 0.3f, 0.3f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	glDisable(GL_CULL_FACE);
	glUseProgram(m_meshdebug_shader);
	SetCameraUniforms(m_meshdebug_shader);
	glBindVertexArray(m_mesh_vao);
	glPolygonMode(GL_FRONT_AND_BACK, m_mesh_wireframe ? GL_LINE : GL_FILL);
	glDrawArrays(GL_TRIANGLES, 0, m_mesh_vertex_count);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glBindVertexArray(0);
	glUseProgram(0);
}

void Window::RenderSDF() {
	glClearColor(0.3f, 0.3f, 0.3f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	glUseProgram(m_sdf_shader);

	glUniform2i(glGetUniformLocation(m_sdf_shader, "uResolution"), Window::width, Window::height);
	glUniform3f(glGetUniformLocation(m_sdf_shader, "center"), Window::orbiter.center[0], Window::orbiter.center[1], Window::orbiter.center[2]);
	glm::vec3 eye = std::cos(Window::orbiter.psi) * glm::vec3(std::cos(Window::orbiter.phi), std::sin(Window::orbiter.phi), 0.f) + glm::vec3(0.f, 0.f, std::sin(Window::orbiter.psi));
	eye = Window::orbiter.radius * normalize(eye);
	glUniform3f(glGetUniformLocation(m_sdf_shader, "eye"), eye[0], eye[1], eye[2]);
	glUniform1f(glGetUniformLocation(m_sdf_shader, "focal"), Window::orbiter.focal);
	glUniform3f(glGetUniformLocation(m_sdf_shader, "up"), Window::orbiter.up[0], Window::orbiter.up[1], Window::orbiter.up[2]);

	glBindVertexArray(m_sdf_vao);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
	glBindVertexArray(0);
	glUseProgram(0);
}

void Window::RenderCarved() {
	glClearColor(0.3f, 0.3f, 0.3f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	glUseProgram(m_carved_shader);

	glUniform2i(glGetUniformLocation(m_carved_shader, "uResolution"), Window::width, Window::height);
	glUniform3f(glGetUniformLocation(m_carved_shader, "center"), Window::orbiter.center[0], Window::orbiter.center[1], Window::orbiter.center[2]);
	glm::vec3 eye = std::cos(Window::orbiter.psi) * glm::vec3(std::cos(Window::orbiter.phi), std::sin(Window::orbiter.phi), 0.f) + glm::vec3(0.f, 0.f, std::sin(Window::orbiter.psi));
	eye = Window::orbiter.radius * normalize(eye);
	glUniform3f(glGetUniformLocation(m_carved_shader, "eye"), eye[0], eye[1], eye[2]);
	glUniform1f(glGetUniformLocation(m_carved_shader, "focal"), Window::orbiter.focal);
	glUniform3f(glGetUniformLocation(m_carved_shader, "up"), Window::orbiter.up[0], Window::orbiter.up[1], Window::orbiter.up[2]);

	glUniform1i(glGetUniformLocation(m_carved_shader, "nb_spheres"), m_sc.GetSpheresetSize());
	glm::vec4 big_sphere = m_sc.GetInitialSphere();
	glUniform4f(glGetUniformLocation(m_carved_shader, "big_sphere"), big_sphere.x, big_sphere.y, big_sphere.z, big_sphere.w);
	//glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, m_carved_buffer);

	glBindTexture(GL_TEXTURE_2D, m_carved_texture);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

	glBindVertexArray(m_sdf_vao);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
	glBindVertexArray(0);
	glUseProgram(0);
}

void Window::RenderBound() {
	glClearColor(0.3f, 0.3f, 0.3f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	glUseProgram(m_bound_shader);

	glUniform2i(glGetUniformLocation(m_bound_shader, "uResolution"), Window::width, Window::height);
	glUniform3f(glGetUniformLocation(m_bound_shader, "center"), Window::orbiter.center[0], Window::orbiter.center[1], Window::orbiter.center[2]);
	glm::vec3 eye = std::cos(Window::orbiter.psi) * glm::vec3(std::cos(Window::orbiter.phi), std::sin(Window::orbiter.phi), 0.f) + glm::vec3(0.f, 0.f, std::sin(Window::orbiter.psi));
	eye = Window::orbiter.radius * normalize(eye);
	glUniform3f(glGetUniformLocation(m_bound_shader, "eye"), eye[0], eye[1], eye[2]);
	glUniform1f(glGetUniformLocation(m_bound_shader, "focal"), Window::orbiter.focal);
	glUniform3f(glGetUniformLocation(m_bound_shader, "up"), Window::orbiter.up[0], Window::orbiter.up[1], Window::orbiter.up[2]);

	glUniform1i(glGetUniformLocation(m_bound_shader, "nb_hplanes"), m_sc.GetConvexHullSize());
	//glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, m_bound_buffer);

	glBindTexture(GL_TEXTURE_2D, m_bound_texture);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

	glBindVertexArray(m_sdf_vao);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
	glBindVertexArray(0);
	glUseProgram(0);
}

void Window::RenderSdfBound() {
	RenderMeshPass();

	glClearColor(0.3f, 0.3f, 0.3f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	glUseProgram(m_sdfbound_shader);
	SetCameraUniforms(m_sdfbound_shader);

	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, m_mesh_tex);
	glUniform1i(glGetUniformLocation(m_sdfbound_shader, "mesh_tex"), 0);

	glBindVertexArray(m_sdf_vao);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
	glBindVertexArray(0);
	glUseProgram(0);
}

// previous method: per-pixel half-plane traveling over the hull planes (kept for comparison)
void Window::RenderSdfBoundPlanes() {
	glClearColor(0.3f, 0.3f, 0.3f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	glUseProgram(m_sdfboundplanes_shader);
	SetCameraUniforms(m_sdfboundplanes_shader);
	glUniform1i(glGetUniformLocation(m_sdfboundplanes_shader, "nb_hplanes"), m_sc.GetConvexHullSize());

	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, m_bound_texture);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glUniform1i(glGetUniformLocation(m_sdfboundplanes_shader, "hplanes_tex"), 0);

	glBindVertexArray(m_sdf_vao);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
	glBindVertexArray(0);
	glUseProgram(0);
}

void Window::RenderSdfBox() {
	glClearColor(0.3f, 0.3f, 0.3f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	glUseProgram(m_sdfbox_shader);

	glUniform2i(glGetUniformLocation(m_sdfbox_shader, "uResolution"), Window::width, Window::height);
	glUniform3f(glGetUniformLocation(m_sdfbox_shader, "center"), Window::orbiter.center[0], Window::orbiter.center[1], Window::orbiter.center[2]);
	glm::vec3 eye = std::cos(Window::orbiter.psi) * glm::vec3(std::cos(Window::orbiter.phi), std::sin(Window::orbiter.phi), 0.f) + glm::vec3(0.f, 0.f, std::sin(Window::orbiter.psi));
	eye = Window::orbiter.radius * normalize(eye);
	glUniform3f(glGetUniformLocation(m_sdfbox_shader, "eye"), eye[0], eye[1], eye[2]);
	glUniform1f(glGetUniformLocation(m_sdfbox_shader, "focal"), Window::orbiter.focal);
	glUniform3f(glGetUniformLocation(m_sdfbox_shader, "up"), Window::orbiter.up[0], Window::orbiter.up[1], Window::orbiter.up[2]);

	Box box = sdf::bounding_box(m_sdf_shape);
	glUniform3f(glGetUniformLocation(m_sdfbox_shader, "box_min"), box.bmin.x, box.bmin.y, box.bmin.z);
	glUniform3f(glGetUniformLocation(m_sdfbox_shader, "box_max"), box.bmax.x, box.bmax.y, box.bmax.z);

	glBindVertexArray(m_sdf_vao);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
	glBindVertexArray(0);
	glUseProgram(0);
}

void Window::Render() {
	switch (m_render_mode) {
	case render_mode::SDF:
		RenderSDF();
		break;
	case render_mode::CARVED:
		RenderCarved();
		break;
	case render_mode::BOUND:
		RenderBound();
		break;
	case render_mode::SDF_BOUND:
		RenderSdfBound();
		break;
	case render_mode::SDF_BOX:
		RenderSdfBox();
		break;
	case render_mode::MESH:
		RenderMesh();
		break;
	case render_mode::SDF_BOUND_PLANES:
		RenderSdfBoundPlanes();
		break;
	default:
		break;
	}
}

void Window::Update() {

	ProcessInputs();

	// Main Render
	Render();
	
	// UI Rendering
	ImGui_ImplOpenGL3_NewFrame();
	ImGui_ImplGlfw_NewFrame();
	ImGui::NewFrame();
	
	GUI();

	ImGui::Render();
	ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
	

	// Swap buffers
	glfwSwapBuffers(windowPtr);
	glfwPollEvents();
}

bool Window::GetKey(int key) {
	return bool(glfwGetKey(windowPtr, key));
}

bool Window::GetMousePressed(int mouse) {
	return bool(glfwGetMouseButton(windowPtr, mouse));
}

glm::vec2 Window::GetMousePosition() {
	double x, y;
	glfwGetCursorPos(windowPtr, &x, &y);
	return glm::vec2(x, y);
}

bool Window::Exit() {
	return glfwWindowShouldClose(windowPtr) || glfwGetKey(windowPtr, GLFW_KEY_ESCAPE);
}

int Window::GetWidth() {
	return width;
}

int Window::GetHeight() {
	return height;
}

GLFWwindow* Window::getPointer() {
	return windowPtr;
}

void Window::ResetCamera() {
	Window::orbiter = Window::Orbiter();
}