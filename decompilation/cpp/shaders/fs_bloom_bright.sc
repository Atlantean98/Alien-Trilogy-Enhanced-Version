$input v_texcoord0, v_color0, v_fog, v_affine
#include <bgfx_shader.sh>
SAMPLER2D(s_tex,0);
uniform vec4 u_bloom;
void main(){vec3 c=texture2DLod(s_tex,v_texcoord0,0.0).rgb;float luma=dot(c,vec3(0.2126,0.7152,0.0722));float t=max(u_bloom.x-u_bloom.y,0.0);float w=clamp((luma-t)/(2.0*u_bloom.y+1e-4),0.0,1.0);gl_FragColor=vec4(c*w,1.0);}
