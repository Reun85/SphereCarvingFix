#version 330 core

uniform ivec2 uResolution;

uniform vec3 center = vec3(0);
uniform vec3 eye = vec3(10, 0, 0);
uniform float focal = 2.;
uniform vec3 up = vec3(0, 0, 1);

flat in vec4 vPlane;

// R : min over entry hits of t       (t_near)
// G : min over exit hits of -t       (-t_far)
// to be used with glBlendEquation(GL_MIN), cleared to BIG
out vec4 FragColor;

const float BIG = 1e30;

void main() {
    float screen_ratio = float(uResolution.x) / float(uResolution.y);

    vec2 u = vec2(gl_FragCoord.x / float(uResolution.x), gl_FragCoord.y / float(uResolution.y));
    u -= 0.5;
    u *= 0.4;

    vec3 view_axis = normalize(center - eye);
    vec3 local_x = normalize(cross(view_axis, up));
    vec3 local_y = normalize(cross(local_x, view_axis));

    vec3 ro = eye + u.x * local_x * screen_ratio + u.y * local_y;
    vec3 focal_point = eye - focal * view_axis;
    vec3 rd = normalize(ro - focal_point);

    vec3 n = vPlane.xyz;
    float den = dot(rd, n);
    if (abs(den) < 1e-8) discard;

    float t = (vPlane.w - dot(ro, n)) / den;

    if (den < 0.) FragColor = vec4(t, BIG, 0., 0.);
    else          FragColor = vec4(BIG, -t, 0., 0.);
}
