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
    vec2 point=dst.xy+uv*dst.zw;
    if(src.z==-51.0){
        // Three projected vertices and one degenerate strip vertex.
        point=gl_VertexID==0?dst.xy:gl_VertexID==1?dst.zw:src.xy;
        tile.z=-1.0;
    }else if(src.z==-47.0&&src.w>=10.0){
        point.x+=(.5-uv.y)*.22*dst.z*src.y/src.x;
        tile.w-=10.0;
    }
    gl_Position=vec4(point*vec2(2,-2)+vec2(-1,1),0,1);
}
