$input v_texcoord0, v_color0, v_fog, v_affine
#include <bgfx_shader.sh>
SAMPLER2D(s_ssao,0);
void main(){gl_FragColor=vec4(texture2D(s_ssao,v_texcoord0).rgb,1.0);}
