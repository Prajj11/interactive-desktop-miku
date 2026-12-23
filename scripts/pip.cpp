// Pip • draw articulated poses directly into supersampled, transparent frames.
#include "../src/motion.h"
#include <QGuiApplication>
#include <QPainter>
#include <QPainterPath>
#include <QDir>

static QImage draw(QString a, double t) {
    QImage img(480,480,QImage::Format_ARGB32_Premultiplied);
    img.fill(Qt::transparent);
    QPainter p(&img);
    p.scale(4,4);p.translate(4.8,9.6);p.scale(.92,.92);
    p.setRenderHint(QPainter::Antialiasing);
    const QColor ink("#362039"), skin("#ffe4c4"), coral("#ff704d"), red("#c23252"),
        gold("#ffcc40"), milk("#fff7dc"), teal("#106273"), mint("#6af1c6");
    auto pen=[&](QColor c,double w){
        if(w==0)p.setPen(Qt::NoPen);
        else p.setPen(QPen(c,w,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
    };
    auto dot=[&](double x,double y,double w,double h,QColor c,double stroke=2.1){
        pen(ink,stroke);p.setBrush(c);p.drawEllipse(QPointF(x,y),w,h);
    };
    auto line=[&](double x,double y,double X,double Y,QColor c,double w){
        pen(c,w);p.drawLine(QPointF(x,y),QPointF(X,Y));
    };
    auto shape=[&](QPainterPath path,QColor c,double w=2.1){
        pen(ink,w);p.setBrush(c);p.drawPath(path);
    };
    auto spark=[&](double x,double y,double r,QColor c){
        QPainterPath path;path.moveTo(x,y-r);
        for(int i=1;i<=8;i++){
            double ang=M_PI*i/4, s=i%2?.38*r:r;
            path.lineTo(x+s*sin(ang),y-s*cos(ang));
        }
        shape(path,c,1.4);
    };
    bool nap=a=="sleep",sit=a=="sit"||nap,run=a=="run",walk=a=="walk"||run,
        dance=a=="dance",air=a=="air",up=a=="jump",grab=a=="grab",happy=a=="happy",
        stretch=a=="stretch",yawn=a=="yawn",wave=a=="wave",mad=a=="annoyed";
    double u=2*M_PI*t, beat=sin(u), bounce=1-cos(u), stride=walk?beat*(run?15:10):0;
    double lift=walk?3*beat*beat:dance||happy?4*bounce:up?2*bounce:1.1*bounce;
    double low=sit?16:a=="land"?6+2*beat:0;
    double sway=dance?7*beat:grab?6*beat:mad?2*sin(2*u):1.2*beat;
    p.translate(60+sway,80+low-lift);
    // Boots stay on the floor during the planted phase of a step.
    for(int d:{-1,1}){
        double x=d*(sit?19:10)+stride*d, y=33-low+lift;
        if(walk)y-=qMax(0.,cos(u)*d)*(run?12:8);
        if(dance){x+=d*4;y-=qMax(0.,beat*d)*10;}
        if(grab||up||air){y=27+d*4*beat;x+=d*(air?8:3)+sway*.6;}
        if(happy)y-=lift;
        if(stretch)y-=3;
        line(7*d,9,x,y,ink,11);line(7*d,9,x,y,milk,6);
        line(x,y-5,x,y,teal,8);
        dot(x+1,y,8,4.5,ink);
        line(x-4,y+2,x+6,y+2,mint,1.7);dot(x+3,y-2,2,1,gold,0);
    }
    // Bell skirt, sailor jacket and ribbon.
    QPainterPath skirt;skirt.moveTo(-13,0);skirt.lineTo(-21,15);skirt.quadTo(0,24,21,15);
    skirt.lineTo(13,0);skirt.closeSubpath();shape(skirt,teal);
    for(int d:{-1,1})line(d*9,7,d*12,15,mint,2);
    line(-4,16,4,16,gold,2);
    dot(0,0,14,11,milk);
    for(int d:{-1,1}){
        double x=d*24,y=9+beat*2;
        if(walk)y=8+d*beat*6;
        if(grab||stretch||up||happy){x=d*32;y=-10+beat*3;}
        if(wave&&d>0){x=36+4*beat;y=-9+3*cos(u);}
        if(air||dance){x=d*33;y=-1+9*d*beat;}
        if(sit||yawn||mad){x=d*7;y=6;}
        line(d*12,-2,x,y,ink,13);line(d*12,-2,x,y,teal,9);
        dot(x,y,5,5,skin);
        line(d*13,-2,.65*x+d*4,y*.62,mint,4);
    }
    spark(0,2,6,gold);
    p.translate(walk?3:0,-32+(nap?5:0));
    p.rotate(nap?15+2*beat:a=="curious"?-13:grab?-6*beat:dance?10*beat:2*beat);
    // Short flame-shaped hair, asymmetric side curl and a sprouting ribbon.
    dot(0,0,34,31,red);
    for(int d:{-1,1}){
        p.save();p.scale(d,1);
        QPainterPath curl;curl.moveTo(21,-15);curl.quadTo(36,-14,35,7);
        curl.quadTo(35,18,42,15+beat*2);curl.cubicTo(40,32,17,32,16,14);
        shape(curl,coral);p.restore();
    }
    dot(0,5,28,23,skin);
    QPainterPath bangs;bangs.moveTo(-29,8);bangs.cubicTo(-44,-43,33,-45,30,6);
    bangs.quadTo(16,1,12,-12);bangs.quadTo(10,-1,-7,0);bangs.lineTo(-3,-8);
    bangs.quadTo(-11,0,-19,-2);bangs.lineTo(-15,-8);bangs.quadTo(-26,-5,-29,8);
    shape(bangs,coral);
    line(-16,-17,-10,-20,QColor("#ffbd72"),4);dot(-5,-21,2,2,milk,0);
    p.save();p.translate(-12,-26);p.rotate(6*beat);
    QPainterPath bow;bow.moveTo(0,1);bow.cubicTo(-23,7,-24,-20,-11,-13);
    bow.lineTo(0,-3);bow.cubicTo(10,-26,26,-5,0,1);shape(bow,gold);
    dot(0,0,4,4,mint);p.restore();
    double glance=walk?2:a=="curious"?-2:0;
    for(int d:{-1,1}){
        dot(d*32,3,6,10,teal);line(d*33,0,d*33,6,mint,3);
        dot(d*18,16,5,2.3,QColor("#ff9e8d"),0);
        double x=d*12+glance;
        bool blink=a=="idle"&&t>=.8&&t<.875;
        if(nap||yawn||happy||blink||stretch){
            double k=happy||stretch?-3:2;
            line(x-5,10,x,10+k,ink,2.4);line(x,10+k,x+5,10,ink,2.4);
        }else{
            dot(x,9,5.6,7.6,ink,0);dot(x,11,4,4,teal,0);dot(x,13,3,1.6,mint,0);
            dot(x-1.5,5,2.2,2.2,milk,0);line(x+d*3,4,x+d*6,3,ink,1.7);
            if(mad)line(x-d*5,3,x+d*5,-1,ink,2.5);
        }
    }
    if(yawn||air||happy||dance||grab)dot(glance,18,3.5,3+beat,red,1.6);
    else {line(-2,18,0,mad?17:19,ink,1.5);line(0,mad?17:19,2,18,ink,1.5);}
    // Headset microphone.
    line(30,10,21,21,ink,2);line(21,21,15,21,ink,2);dot(14,21,3,2,teal,1.4);
    spark(22,-13,7,milk);
    if(happy||wave||dance)spark(41,-21+3*beat,6+beat,gold);
    if(nap){
        for(int i=0;i<2;i++){
            double x=24+8*i,y=-31-10*i+beat*3;
            line(x,y,x+6,y,teal,2.5);line(x+6,y,x,y+7,teal,2.5);line(x,y+7,x+6,y+7,teal,2.5);
        }
    }
    p.end();return img.scaled(120,120,Qt::IgnoreAspectRatio,Qt::SmoothTransformation);
}
int main(int argc,char** argv){
    QGuiApplication app(argc,argv);
    for(auto name:poses){
        int n=name=="idle"?40:name=="sleep"?20:name=="run"||name=="air"||name=="jump"?6:name=="land"?2:10;
        QImage sheet(120*n,120,QImage::Format_ARGB32_Premultiplied);sheet.fill(Qt::transparent);
        QPainter p(&sheet);
        for(int i=0;i<n;i++)p.drawImage(120*i,0,draw(name,double(i)/n));
        p.end();
        if(!sheet.save("assets/Pip/sprites/"+name+".png"))return 1;
    }
}
