layout(location=0) in vec4 dst;
layout(location=1) in vec4 src;
layout(location=2) in vec4 tint;
out vec2 uv;
flat out vec4 tile;
flat out vec4 color;
void main(){
    uv=vec2(float(gl_VertexID & 1),float(gl_VertexID >> 1));
    tile=src;
    color=tint;
    gl_Position=vec4((dst.xy+uv*dst.zw)*vec2(2,-2)+vec2(-1,1),0,1);
}
