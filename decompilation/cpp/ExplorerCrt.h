#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
// The CRT filter (Options > Graphics): a picture multiplied over the finished frame - scanlines at the original's 240
// lines however tall the window, a faint aperture-grille stripe of red, green and blue, and corners darkening as a tube's
// did. Each pixel holds per-channel multipliers (BGRA8, 255 = unchanged), the same for the GPU and the software renderer.
inline std::vector<unsigned> explorerCrtMask(int width,int height){
 std::vector<unsigned> mask(size_t(std::max(1,width))*std::max(1,height));
 const double cx=width*.5,cy=height*.5,reach=cx*cx+cy*cy,lines=240./std::max(1,height);
 std::vector<double> row(size_t(std::max(1,height)));
 for(int y=0;y<height;++y){const double phase=std::fmod((y+.5)*lines,1.);row[size_t(y)]=.62+.38*std::sin(phase*3.14159265358979);}   // dark between lines
 const int triad=std::max(3,int(std::lround(width/640.))*3);   // a stripe triad per 3 pixels, wider on big screens
 for(int y=0;y<height;++y)for(int x=0;x<width;++x){
  const double edge=((x-cx)*(x-cx)+(y-cy)*(y-cy))/reach,shade=row[size_t(y)]*(1-.28*edge*edge);
  const int stripe=(x%triad)*3/triad;double r=.92,g=.92,b=.92;(stripe==0?r:stripe==1?g:b)=1.;
  auto channel=[&](double c){return unsigned(std::clamp(std::lround(255*shade*c),0L,255L));};
  mask[size_t(y)*width+x]=0xff000000u|(channel(r)<<16)|(channel(g)<<8)|channel(b);
 }
 return mask;
}
// Scanlines (Options > Graphics, as an OSSC shows 240p): each of the original's 240 lines a band of pixel rows where that
// line lands on screen (top and span: the picture's rows, inside integer scaling's bars), its upper half as it is and its
// lower half darkened by the strength (10-100%; 100 leaves them black). At 1440 a band is 6 rows, at 1080 5 and 4 in turn.
// Multiplied into a mask as above: the CRT filter's, or a plain white one.
inline void explorerScanlines(std::vector<unsigned>& mask,int width,int height,unsigned strength,int top=0,int span=0){
 if(width<1||height<1||!strength||mask.size()<size_t(width)*height)return;if(span<=0)span=height;
 const unsigned keep=255*(100-std::min(strength,100u))/100;
 for(int line=0;line<240;++line){const int start=top+int(std::floor(line*span/240.+.5)),end=top+int(std::floor((line+1)*span/240.+.5)),dark=(end-start)/2;
  for(int y=std::max(0,end-dark);y<std::min(height,end);++y)for(int x=0;x<width;++x){auto& k=mask[size_t(y)*width+x];k=0xff000000u|((k>>16&255)*keep/255)<<16|((k>>8&255)*keep/255)<<8|(k&255)*keep/255;}}
}
inline std::vector<unsigned> explorerFrameMask(int width,int height,bool crt,unsigned scanlines,int top=0,int span=0){
 auto mask=crt?explorerCrtMask(width,height):std::vector<unsigned>(size_t(std::max(1,width))*std::max(1,height),0xffffffffu);
 explorerScanlines(mask,width,height,scanlines,top,span);return mask;
}
