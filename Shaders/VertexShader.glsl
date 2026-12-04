#version 330

layout(location = 0) in vec3 v_position;
layout(location = 1) in vec3 v_color;

uniform mat3 Model;
uniform mat3 View;
uniform mat3 Projection;

out vec3 color;

void main()
{
    color = v_color;
    vec3 world_pos = Projection * View * Model * vec3(v_position.xy, 1);
    gl_Position = vec4(world_pos.xy, 0, 1);
}
