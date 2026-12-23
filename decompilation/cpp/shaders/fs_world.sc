$input v_texcoord0, v_color0, v_fog, v_affine
#include <bgfx_shader.sh>
SAMPLER2D(s_tex,0);
SAMPLER2D(s_grade,1);   // Graphics > Brightness's tone curve, 256x1 (z of u_brightness switches it on, for the world)
uniform vec4 u_screen;
uniform vec4 u_retro;   // y: textures mapped without perspective (PS1 wobble); z: PS1 dithering
uniform vec4 u_brightness;   // x: the brightness curve's exponent (Options > Graphics), 1 for the HUD; z: the tone curve on
void main(){
 vec2 uv=u_retro.y>0.5?v_affine/v_fog.x:v_texcoord0;
 vec4 t=texture2D(s_tex,uv);
 if(t.a<0.5)discard;
 float fog=(255.0-clamp(floor(v_fog.x/(12.0*max(u_brightness.y,1.0)))-170.0,0.0,255.0))/256.0;   // y: Draw distance's scale
 vec3 c=pow(max(t.rgb*v_color0.rgb*mix(1.0,fog,v_fog.y),vec3(0.0,0.0,0.0)),vec3(u_brightness.x,u_brightness.x,u_brightness.x));
 if(u_brightness.z>0.5){vec3 g=clamp(c,0.0,1.0)*(255.0/256.0)+vec3(0.5/256.0,0.5/256.0,0.5/256.0);c=vec3(texture2D(s_grade,vec2(g.r,0.5)).r,texture2D(s_grade,vec2(g.g,0.5)).g,texture2D(s_grade,vec2(g.b,0.5)).b);}
 float filterMode=u_screen.w;
 if(filterMode>0.5){
  float lum=clamp(dot(c,vec3(0.299,0.587,0.114)),0.0,1.0);
  float lift=pow(lum,0.72);
  if(filterMode<1.5){
   float value=clamp((lift-0.38)*1.85+0.35,0.0,1.0);c=vec3(value,value,value);
  }else if(filterMode<2.5){
   float value=clamp(pow(lum,0.58)*1.35,0.0,1.0);c=vec3(value*0.035,value,value*0.12);
  }else if(filterMode<3.5){
   float value=clamp((lift-0.32)*1.4+0.35,0.0,1.0);c=vec3(value*0.30,value*0.82,min(1.0,value*1.05+0.035));
  }else if(filterMode<4.5){
   float value=clamp(lift*1.18,0.0,1.0);c=vec3(min(1.0,value*1.30),value*0.64,value*0.055);
  }else if(filterMode<5.5){
   float value=clamp((lift-0.3)*1.25+0.3,0.0,1.0);c=vec3(min(1.0,value*1.18),value*0.85,value*0.48);
  }else if(filterMode<6.5){
   float heat=pow(lum,0.65)*5.0;
   if(heat<1.0)c=mix(vec3(0.005,0.005,0.06),vec3(0.10,0.025,0.48),heat);
   else if(heat<2.0)c=mix(vec3(0.10,0.025,0.48),vec3(0.72,0.025,0.25),heat-1.0);
   else if(heat<3.0)c=mix(vec3(0.72,0.025,0.25),vec3(1.0,0.18,0.015),heat-2.0);
   else if(heat<4.0)c=mix(vec3(1.0,0.18,0.015),vec3(1.0,0.78,0.02),heat-3.0);
   else c=mix(vec3(1.0,0.78,0.02),vec3(1.0,1.0,0.90),min(1.0,heat-4.0));
  }
 }
 if(u_retro.z>0.5){   // the PlayStation GPU's dither: a 4x4 offset (-4..3 of 255) by screen pixel, then cut to 5 bits a channel
  vec2 cell=mod(floor(gl_FragCoord.xy),4.0);float i=cell.y*4.0+cell.x;
  float d=i<0.5?-4.0:i<1.5?0.0:i<2.5?-3.0:i<3.5?1.0:i<4.5?2.0:i<5.5?-2.0:i<6.5?3.0:i<7.5?-1.0:i<8.5?-3.0:i<9.5?1.0:i<10.5?-4.0:i<11.5?0.0:i<12.5?3.0:i<13.5?-1.0:i<14.5?2.0:-2.0;
  c=floor(clamp(clamp(c,0.0,1.0)*255.0+vec3(d,d,d),0.0,255.0)/8.0)/31.0;}
 gl_FragColor=vec4(c,t.a*v_color0.a);
}
