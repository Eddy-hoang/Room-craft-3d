#version 330 core
in vec2 vUv;
out vec4 FragColor;

uniform vec3 uTopColor = vec3(0.115, 0.130, 0.162);
uniform vec3 uBottomColor = vec3(0.082, 0.094, 0.118);
uniform vec3 uCenterGlow = vec3(0.172, 0.194, 0.238);
uniform int uLightStudio = 0;

void main()
{
    // Gradient studio mềm: sáng dịu ở tâm nhìn, chuyển mượt về biên tạo chiều sâu diorama
    vec2 centered = (vUv - vec2(0.5, 0.50)) * vec2(1.08, 1.22);
    float radial = clamp(dot(centered, centered), 0.0, 1.0);
    vec3 baseGrad = mix(uBottomColor, uTopColor, smoothstep(0.0, 1.0, vUv.y));
    vec3 col = mix(uCenterGlow, baseGrad, smoothstep(0.0, 0.92, radial));

    if (uLightStudio != 0) {
        // Bóng đổ mềm nhẹ phía dưới-trái khối phòng diorama trên nền studio sáng ấm
        vec2 sh = (vUv - vec2(0.46, 0.34)) * vec2(2.35, 3.85);
        float drop = exp(-dot(sh, sh) * 2.2);
        col *= (1.0 - 0.105 * drop);
    }

    // Dither rất nhỏ (1/255) triệt tiêu phân bậc 8-bit
    float dither = fract(sin(dot(gl_FragCoord.xy, vec2(12.9898, 78.233))) * 43758.5453) - 0.5;
    col = clamp(col + vec3(dither / 255.0), 0.0, 1.0);
    FragColor = vec4(col, 1.0);
}
