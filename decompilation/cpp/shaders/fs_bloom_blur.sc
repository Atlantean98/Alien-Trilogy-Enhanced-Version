$input v_texcoord0, v_color0, v_fog, v_affine
#include <bgfx_shader.sh>
SAMPLER2D(s_tex,0);
uniform vec4 u_bloom;
void main(){vec3 sum=texture2DLod(s_tex,v_texcoord0,0.0).rgb*6.0;sum+=(texture2DLod(s_tex,v_texcoord0-u_bloom.xy,0.0).rgb+texture2DLod(s_tex,v_texcoord0+u_bloom.xy,0.0).rgb)*4.0;sum+=(texture2DLod(s_tex,v_texcoord0-2.0*u_bloom.xy,0.0).rgb+texture2DLod(s_tex,v_texcoord0+2.0*u_bloom.xy,0.0).rgb);gl_FragColor=vec4(sum/16.0,1.0);}
