#version 330 core

uniform ivec2 uResolution;

// orbiter (same camera model as the ray marching shaders)
uniform vec3 center = vec3(0);
uniform vec3 eye = vec3(10, 0, 0);
uniform float focal = 2.;
uniform vec3 up = vec3(0, 0, 1);

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec4 aPlane;

flat out vec4 vPlane;

void main() {
    float screen_ratio = float(uResolution.x) / float(uResolution.y);

    vec3 view_axis = normalize(center - eye);
    vec3 local_x = normalize(cross(view_axis, up));
    vec3 local_y = normalize(cross(local_x, view_axis));
    vec3 focal_point = eye - focal * view_axis;

    // camera space, origin on the focal point
    vec3 rel = aPos - focal_point;
    float x = dot(rel, local_x);
    float y = dot(rel, local_y);
    float z = dot(rel, view_axis);

    // image plane (at distance focal) spans [-0.2, 0.2] in y, see main() of the marching shaders
    vec2 ndc = vec2(x, y) * focal / max(z, 1e-6) / vec2(0.2 * screen_ratio, 0.2);

    const float n = 1e-3, f = 1000.;
    float zclip = (f + n) / (f - n) * z - 2. * f * n / (f - n);

    gl_Position = vec4(ndc * z, zclip, z);
    vPlane = aPlane;
}
