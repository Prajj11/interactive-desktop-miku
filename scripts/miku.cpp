// Miku • draw articulated poses directly into supersampled, transparent frames.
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
    const QColor ink("#19223e"),skin("#ffe4db"),hair("#24d6e5"),shadow("#117bad"),
        gold("#ffe776"),milk("#f5ffff"),teal("#07668c"),mint("#5ffffa"),pink("#ff4270"),
        dark("#343950"),silver("#d6e3f0");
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
    p.translate(60+sway,74+low-lift);
    // Twin-tails swing behind the arms, trailing each footfall.
    for(int d:{-1,1}){
        p.save();p.scale(d,1);
        double wave=sin(u-1.1)*3-d*sway*.67-(walk?5*d:0);
        double tip=35-low+lift*.65-(up||air?12:0);
        double edge=54-d*sway*.7+wave*.4;
        QPainterPath tail;
        tail.moveTo(22,-52);
        tail.cubicTo(43,-78,edge-3,-32,edge,-11);
        tail.cubicTo(edge+6,14,edge+3,tip-3,28+wave,tip);
        tail.quadTo(41+wave,tip-8,39+wave*.4,tip-20);
        tail.cubicTo(29+wave,3,35,-28,22,-52);
        QLinearGradient col(0,-54,0,tip);
        col.setColorAt(0,mint);col.setColorAt(.38,hair);col.setColorAt(1,shadow);
        pen(ink,2);p.setBrush(col);p.drawPath(tail);
        p.setClipPath(tail);
        QPainterPath shine;shine.moveTo(32,-52);
        shine.cubicTo(edge-6,-45,edge+3,tip-10,34+wave,tip-3);
        pen(mint,2.1);p.setBrush(Qt::NoBrush);p.drawPath(shine);
        line(41,-35,44,-25,milk,2);
        p.restore();
    }
    // Boots stay on the floor during the planted phase of a step.
    for(int d:{-1,1}){
        double x=d*(sit?19:10)+stride*d, y=39-low+lift;
        if(walk)y-=qMax(0.,cos(u)*d)*(run?12:8);
        if(dance){x+=d*4;y-=qMax(0.,beat*d)*10;}
        if(grab||up||air){y=33+d*4*beat;x+=d*(air?8:3)+sway*.6;}
        if(happy)y-=lift;
        if(stretch)y-=3;
        line(7*d,9,x,y,ink,11);line(7*d,9,x,y,dark,6);
        line(x,y-5,x,y,ink,8);
        dot(x+1,y,8,4.5,ink);
        line(x-4,y+2,x+6,y+2,mint,1.7);dot(x+3,y-2,2,1,gold,0);
    }
    // Pleated charcoal skirt with cyan piping and a silver vest.
    QPainterPath skirt;skirt.moveTo(-12,6);skirt.lineTo(-21,21);skirt.quadTo(0,29,21,21);
    skirt.lineTo(12,6);skirt.closeSubpath();shape(skirt,dark);
    for(int d:{-1,1}){
        line(d*8,11,d*12,21,ink,2.5);
        line(0,23,d*18,20,hair,2);
    }
    for(int d:{-1,1}){
        double x=d*24,y=15+beat*2;
        if(walk)y=14+d*beat*6;
        if(grab||stretch||up||happy){x=d*36;y=-10+beat*3;}
        if(wave&&d>0){x=39+4*beat;y=-9+3*cos(u);}
        if(air||dance){x=d*35;y=-1+9*d*beat;}
        if(sit||yawn||mad){x=d*7;y=12;}
        line(d*10,-2,x,y,ink,12);line(d*10,-2,x,y,skin,8);
        line(.52*x+d*5,y*.52,x,y,ink,13);
        line(.52*x+d*5,y*.52,x,y,dark,9);
        dot(x,y,5,5,skin);
        dot(x*.8+d*2,y*.8,4,2,hair,1);
    }
    QPainterPath vest;vest.moveTo(-11,-7);vest.lineTo(-14,13);vest.lineTo(0,16);
    vest.lineTo(14,13);vest.lineTo(11,-7);vest.closeSubpath();shape(vest,silver);
    line(-9,-3,0,1,teal,3);line(9,-3,0,1,teal,3);
    QPainterPath tie;tie.moveTo(0,-4);tie.lineTo(-4,12);tie.lineTo(0,17);
    tie.lineTo(4,12);tie.closeSubpath();shape(tie,hair,1.5);
    p.translate(walk?3:0,-32+(nap?5:0));
    p.rotate(nap?15+2*beat:a=="curious"?-13:grab?-6*beat:dance?10*beat:2*beat);
    // Swept turquoise fringe and black rectangular hair bands.
    dot(0,0,34,32,shadow);
    dot(0,5,28,23,skin);
    for(int d:{-1,1}){
        p.save();p.scale(d,1);p.translate(29,-20);p.rotate(-18);
        pen(ink,2);p.setBrush(dark);p.drawRoundedRect(-5,-13,11,27,2,2);
        line(2,-10,2,10,pink,2.4);p.restore();
    }
    QPainterPath bangs;bangs.moveTo(-28,18);bangs.cubicTo(-54,-52,49,-52,28,18);
    bangs.quadTo(25,5,16,-8);bangs.lineTo(18,2);
    bangs.quadTo(6,-3,5,-14);bangs.quadTo(3,0,-5,6);
    bangs.lineTo(-4,-10);bangs.quadTo(-10,0,-18,2);
    bangs.lineTo(-15,-8);bangs.quadTo(-24,1,-28,18);
    QLinearGradient cap(0,-34,0,13);cap.setColorAt(0,mint);cap.setColorAt(.5,hair);cap.setColorAt(1,shadow);
    pen(ink,2);p.setBrush(cap);p.drawPath(bangs);
    line(-20,-17,-14,-22,mint,4);dot(-9,-23,2,1.5,milk,0);
    line(16,-16,20,-12,mint,3);
    double glance=walk?2:a=="curious"?-2:0;
    for(int d:{-1,1}){
        dot(d*32,3,5,10,dark);line(d*33,0,d*33,6,pink,3);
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
    if(yawn||air||happy||dance||grab)dot(glance,18,3.5,3+beat,pink,1.6);
    else {line(-2,18,0,mad?17:19,ink,1.5);line(0,mad?17:19,2,18,ink,1.5);}
    // Headset microphone.
    line(30,10,21,21,ink,2);line(21,21,15,21,ink,2);dot(14,21,3,2,teal,1.4);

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
        if(!sheet.save("assets/Miku/sprites/"+name+".png"))return 1;
    }
}
