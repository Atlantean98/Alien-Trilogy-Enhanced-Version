$input v_texcoord0, v_color0, v_fog, v_affine
#include <bgfx_shader.sh>
SAMPLER2D(s_photoDepth,0);
uniform vec4 u_ssao;   // x/y: sample radius in UV (texels over texture size), z: strength, w: occlusion range in depth units
float readDepth(vec2 uv){return min(65535.0,dot(texture2DLod(s_photoDepth,uv,0.0).rgb,vec3(1.0,1.0/255.0,1.0/65025.0))*65536.0);}
void main(){float depth=readDepth(v_texcoord0);float occlusion=0.0;for(int i=0;i<16;++i){float angle=float(i)*2.39996323;float distance=sqrt((float(i)+0.5)/16.0);float neighbor=readDepth(v_texcoord0+vec2(cos(angle),sin(angle))*distance*u_ssao.xy);float delta=depth-neighbor;if(delta>0.0&&delta<u_ssao.w)occlusion+=min(delta/u_ssao.w,1.0)*(1.0-distance);}float ao=clamp(1.0-u_ssao.z*occlusion/16.0,0.0,1.0);gl_FragColor=vec4(ao,ao,ao,1.0);}
