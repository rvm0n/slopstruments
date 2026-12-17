#pragma once
namespace art {
using G=Graphics;
using R=Rectangle<float>;
using P=Point<float>;
constexpr int white=0xffffff,black=0x000000,silver=0xc4c4c4;
inline Colour c(int v){return Colour(0xff000000u|uint32_t(v));}
inline void box(G& g,R rect,int col){g.setColour(c(col));g.fillRect(rect);}
inline void grad(G& g,R rect,int a,int b,bool horiz=false){
    g.setGradientFill(ColourGradient(c(a),rect.getTopLeft(),c(b),horiz?rect.getTopRight():rect.getBottomLeft(),false));
    g.fillRect(rect);
}
inline void bevel(G& g,R r,int col=silver,bool down=false){
    int a=down?0x292124:white,b=down?white:0x292124;
    box(g,r,b);box(g,r.withTrimmedBottom(2).withTrimmedRight(2),a);
    box(g,r.reduced(2),down?0xeaeaef:0x747478);
    box(g,r.reduced(2).withTrimmedBottom(2).withTrimmedRight(2),down?0x666666:0xeaeaef);
    box(g,r.reduced(4),col);
}
inline Font font(String face,float size,int style=0){return Font(FontOptions(face,size,style));}
inline void txt(G& g,String s,R r,float h,int col=white,String face="Arial",int style=Font::bold,int align=Justification::centred){
    g.setColour(c(col));g.setFont(font(face,h,style));g.drawText(s,r,align,false);
}
inline void line(G& g,float x,float y,float a,float b,int col,float size=1){
    g.setColour(c(col));g.drawLine(x,y,a,b,size);
}
inline void oval(G& g,R r,int col){g.setColour(c(col));g.fillEllipse(r);}
inline void poly(G& g,std::initializer_list<P> pts,int top,int bottom=-1,float stroke=0,int edge=0){
    Path p; p.startNewSubPath(*pts.begin());for(auto v:pts)p.lineTo(v);p.closeSubPath();
    if(bottom<0)g.setColour(c(top));else g.setGradientFill(ColourGradient(c(top),p.getBounds().getTopLeft(),c(bottom),p.getBounds().getBottomLeft(),false));
    g.fillPath(p);if(stroke>0){g.setColour(c(edge));g.strokePath(p,PathStrokeType(stroke));}
}
inline void lettering(G& g,String s,String family,int style,R rect,int top,int mid,int bot,float track=0){
 GlyphArrangement glyph;glyph.addLineOfText(font(family,90,style).withExtraKerningFactor(track),s,0,0);
 Path logo;glyph.createPath(logo);logo.scaleToFit(rect.getX(),rect.getY(),rect.getWidth(),rect.getHeight(),false);
 g.setColour(c(0x000000).withAlpha(.68f));g.fillPath(logo,AffineTransform::translation(1.6f,2.1f));
 ColourGradient foil(c(top),rect.getTopLeft(),c(bot),rect.getBottomLeft(),false);foil.addColour(.54,c(mid));g.setGradientFill(foil);g.fillPath(logo);
}
inline void scene(G& g,bool showTitle=true){
 Graphics::ScopedSaveState save(g);g.reduceClipRegion(10,32,980,176);
 Random rand(64112);
 ColourGradient sky(c(0x2d475b),0,32,c(0xfaa661),0,150,false);
 sky.addColour(.35,c(0x7d8891));sky.addColour(.8,c(0xf9cb92));g.setGradientFill(sky);g.fillRect(10,32,980,130);
 for(int i=0;i<380;++i){
   g.setColour(c(i%2?0x4c494d:0xf9e3ce).withAlpha(.058f));
   g.fillEllipse(rand.nextFloat()*1120-100,34+rand.nextFloat()*96,25+145*rand.nextFloat(),rand.nextFloat()*5);
 }
 g.setGradientFill(ColourGradient(c(0xffedb5),675,130,c(0xffca63).withAlpha(0.f),775,130,true));g.fillRect(550,32,251,120);
 oval(g,{653,109,44,44},0xfffddd);
 for(int b=0;b<2;++b){
   Path m;m.startNewSubPath(10,153);
   for(float x=10;x<991;x+=3){
      float y=136+6*b+4*std::sin(.029f*x+b)+3*std::sin(.073f*x)+rand.nextFloat()*2+9*std::cos(.01f*(x-675));
      m.lineTo(x,y);
   }
   m.lineTo(990,154);m.closeSubPath();g.setColour(c(b?0x393e47:0x716263));g.fillPath(m);
 }
 grad(g,{10,148,980,61},0x968577,0x182b37);
 for(int i=0;i<2600;++i){
    float y=148+60*rand.nextFloat(),x=10+980*rand.nextFloat();
    g.setColour(c(i%2?0x1d303f:0xf8c19c).withAlpha(.13f));
    g.fillRect(x,y,rand.nextFloat()*42,.3f+rand.nextFloat()*.85f);
 }
 for(int i=0;i<220;++i){
   float y=rand.nextFloat(),x=676+(rand.nextFloat()-.5f)*(45+130*y);
   g.setColour(c(0xffde9d).withAlpha(.75f-.54f*y));g.fillRect(x,149+60*y,rand.nextFloat()*19,.4f+rand.nextFloat());
 }
 // The instrument is listing slightly to starboard.
 {Graphics::ScopedSaveState z(g);g.addTransform(AffineTransform::rotation(.112f,817,144));
 int k=0x15181c;
 for(float x:{756,845,931})poly(g,{{x-6,135},{x+6,135},{x+3,180},{x-4,180}},k);
 poly(g,{{717,125},{764,113},{854,102},{950,106},{948,132},{849,148},{717,146}},0x28262a,0x040812);
 poly(g,{{749,115},{851,98},{950,105},{859,119}},0x6e5143,0xba8253);
 for(int i=0;i<18;i++)line(g,756+i*5,115,850+i*5,104,0x302320,1);
 line(g,817,116,830,85,k,4);
 Path lid;lid.startNewSubPath(739,85);lid.lineTo(777,48);lid.cubicTo(864,57,924,68,949,103);lid.lineTo(739,85);
 g.setColour(c(0x0d1116));g.fillPath(lid);
 line(g,777,48,739,85,0xe7be96,1.5f);
 poly(g,{{737,102},{858,107},{858,130},{734,125}},0x28282d,0x101419,1);
 poly(g,{{711,126},{837,132},{837,147},{711,142}},0x151514,0x090d10);
 for(int i=0;i<40;i++){
  float x=737+i*3,y=119+i*.13f;
  poly(g,{{x,y},{x+2.7f,y},{x-18,y+9},{x-21,y+9}},0xc6b7a3);
  if(i%7!=2&&i%7!=6)line(g,x,y,x-13,y+6,black,1.8f);
 }
 }
 for(int i=0;i<660;i++){
    float y=rand.nextFloat()*36,x=703+rand.nextFloat()*250;
    g.setColour(c(i%4?0x132431:0x9b8985).withAlpha(.49f));g.fillRect(x,171+y,rand.nextFloat()*28,rand.nextFloat()*1.7f);
 }
 for(int i=0;i<5;i++){
    g.setColour(c(0xffce96).withAlpha(.42f-i*.068f));g.drawEllipse(723.f-i*14,166.f-i*2,237.f+i*26,13.f+i*5,.9f);
 }
 if(!showTitle)return;
 lettering(g,"Shitway & Sons","Times New Roman",Font::bold|Font::italic,{49,60,547,70},0xfffbef,0xffe6ab,0xe0b05b);
 txt(g,String::fromUTF8("M O D E L   D −"),{48,153,551,36},23,0xfff3cf,"Times New Roman");
}
inline void wood(G& g){
    Random rng(420);
    Image grain(Image::RGB,980,180,false);
    Image::BitmapData data(grain,Image::BitmapData::writeOnly);
    for(int y=0;y<180;++y)for(int x=0;x<980;++x){
        float f=y+6*std::sin(x*.013f+y*.06f)+3*std::sin(x*.04f+std::sin(y*.11f))+5*std::sin(y*.06f);
        float b=.47f+.12f*std::sin(f*.45f)+.10f*std::sin(f*3.1f)+.07f*std::sin(f*1.14f)+.26f*rng.nextFloat();
        data.setPixelColour(x,y,c(0x380d00).interpolatedWith(c(0xf78e24),std::clamp(b,0.f,1.f)));
    }
    g.drawImageAt(grain,10,272);
}
inline void dial(G& g,int i,float x,float value){
    constexpr float y=354;
    constexpr int ink[]={0x00ff27,0xffea00,0x11ffff,0xff6aff,0xfff400,0x7aff19};
    int accent=ink[i];
    oval(g,{x-52,y-50,110,110},0x290f06);
    oval(g,{x-54,y-54,108,108},0x151515);
    for(int k=0;k<=24;++k){
        float a=(k-12)*.197f,s=std::sin(a),t=-std::cos(a);
        float b=k%3?48:44;
        line(g,x+b*s,y+b*t,x+52*s,y+52*t,k<=value*24?accent:0xbcbcbc,2);
    }
    for(int k=0;k<4;++k){
        float rad=43-k*2.7f;
        g.setGradientFill(ColourGradient(c(k%2?0x16131e:white),x,y-rad,c(k%2?white:0x181818),x,y+rad,false));
        g.fillEllipse(x-rad,y-rad,2*rad,2*rad);
    }
    constexpr int dark[]={0x363846,0xb66e0f,0x373c4c,0x82219b,0x2d3e42,0xba0803};
    auto base=c(dark[i]);
    g.setGradientFill(ColourGradient(base.brighter(.9f),x-14,y-20,base.darker(1.1f),x+27,y+28,true));
    g.fillEllipse(x-34,y-34,68,68);
    for(int k=0;k<48;++k){
        float a=k*pit::pi/24;float s=std::sin(a),t=std::cos(a);
        line(g,x+31*s,y+31*t,x+34*s,y+34*t,black,1.1f);
    }
    float a=(value-.5f)*4.72f;
    float s=std::sin(a),t=-std::cos(a);
    line(g,x+8*s,y+8*t,x+35*s,y+35*t,black,7);
    line(g,x+8*s,y+8*t,x+35*s,y+35*t,accent,4);
    oval(g,{x-5,y-5,10,10},0x171420);
    bevel(g,{x-63,412,126,31},0x100f09,true);
    int index=std::min(5,int(value*6));
    const char* hammers[]={"FELT","TOFU","THUMB","LEGO","HAM","BRICK"};
    const char* rooms[]={"DRY","VAN","SHED","TOILET","TUNNEL","IKEA"};
    String readings[]={String("+/- ")+String(roundToInt(127*value*value))+" ct",hammers[index],String(roundToInt(value*100))+" %",String(int(3+(1-value)*10))+" BIT",rooms[index],String(roundToInt(value*100))+" %"};
    txt(g,readings[i],{x-60,415,120,25},18,accent,"Courier New");
}
}
