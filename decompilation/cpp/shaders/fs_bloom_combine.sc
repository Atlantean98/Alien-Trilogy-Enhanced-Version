$input v_texcoord0, v_color0, v_fog, v_affine
#include <bgfx_shader.sh>
SAMPLER2D(s_bloom,0);
uniform vec4 u_bloom;
void main(){gl_FragColor=vec4(texture2DLod(s_bloom,v_texcoord0,0.0).rgb*u_bloom.x,1.0);}
