$input a_position, a_texcoord0, a_color0
$output v_texcoord0, v_color0, v_fog, v_affine
#include <bgfx_shader.sh>
uniform vec4 u_screen;
uniform vec4 u_retro;   // PS1 wobble: x the 240-line grid's step in screen pixels (0 off), y textures without perspective
void main(){
 float z=a_position.z;
 vec2 xy=a_position.xy;
 if(u_retro.x>0.0)xy=floor(xy/u_retro.x+0.5)*u_retro.x;   // corners land on whole PlayStation pixels, so they jitter as they move
 gl_Position=vec4((xy.x*2.0/u_screen.x-1.0)*z,(1.0-xy.y*2.0/u_screen.y)*z,z-32.0,z);
 v_affine=a_texcoord0*z;   // over the perspective-correct z this comes out straight across the screen, as the PlayStation mapped
 v_texcoord0=a_texcoord0;
 v_color0=a_color0;
 v_fog=vec2(z,u_screen.z);
}
