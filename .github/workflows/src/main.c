#include <eadk.h>
#include <stdint.h>
#include <stdbool.h>

const char eadk_app_name[] __attribute__((section(".rodata.eadk_app_name"))) = "Physique";
const uint32_t eadk_api_level __attribute__((section(".rodata.eadk_api_level"))) = 0;

/* ---------- couleurs (RGB565) ---------- */
#define C_BG    0xFFFF
#define C_INK   0x0000
#define C_HEAD  0xFD20
#define C_SEL   0x2D7F
#define C_SOFT  0xE73C
#define C_RES   0x0320
#define C_FORM  0x8010
#define C_BAD   0xC000

/* ---------- petites fonctions maths (pas de libm) ---------- */
#define PI 3.14159265358979323846
static double rsqrt(double x){if(x<=0)return 0;double r=x>1?x:1;for(int i=0;i<80;i++)r=0.5*(r+x/r);return r;}
static double rsin(double x){
  long long k=(long long)(x/(2*PI));x-=k*2*PI;
  if(x>PI)x-=2*PI;if(x<-PI)x+=2*PI;
  double t=x,s=x;for(int n=1;n<20;n++){t*=-x*x/((2*n)*(2*n+1));s+=t;}return s;}
static double rcos(double x){return rsin(x+PI/2);}
static double ratan(double x){
  if(x<0)return -ratan(-x);
  if(x>1)return PI/2-ratan(1/x);
  int h=0;while(x>0.2){x=x/(1+rsqrt(1+x*x));h++;}
  double t=x,s=x;for(int n=1;n<25;n++){t*=-x*x;s+=t/(2*n+1);}
  while(h--)s*=2;return s;}
static double ratan2(double y,double x){
  if(x>0)return ratan(y/x);
  if(x<0)return y>=0?ratan(y/x)+PI:ratan(y/x)-PI;
  return y>0?PI/2:(y<0?-PI/2:0);}
#define DEG (PI/180)
#define G 9.81

/* ---------- texte ---------- */
static char *cat(char *d,const char *s){while(*s)*d++=*s++;*d=0;return d;}
static void fmt(double x,char *s){
  if(x!=x){cat(s,"erreur");return;}
  if(x<0){*s++='-';x=-x;}
  if(x>1e15){cat(s,"infini");return;}
  if(x<1e-12){cat(s,"0");return;}
  int e=0;double m=x;while(m>=10){m/=10;e++;}while(m<1){m*=10;e--;}
  long long q=(long long)(m*1000+0.5);if(q>=10000){q/=10;e++;}
  char dg[4];for(int i=3;i>=0;i--){dg[i]='0'+q%10;q/=10;}
  char t[32];int k=0;
  if(e>=-3&&e<6){
    int pos=e+1;
    if(pos<=0){t[k++]='0';t[k++]='.';for(int i=0;i<-pos;i++)t[k++]='0';for(int i=0;i<4;i++)t[k++]=dg[i];}
    else{for(int i=0;i<pos;i++)t[k++]=i<4?dg[i]:'0';if(pos<4){t[k++]='.';for(int i=pos;i<4;i++)t[k++]=dg[i];}}
    t[k]=0;
    bool dot=false;for(int i=0;i<k;i++)if(t[i]=='.')dot=true;
    if(dot){while(t[k-1]=='0')t[--k]=0;if(t[k-1]=='.')t[--k]=0;}
  }else{
    t[k++]=dg[0];t[k++]='.';for(int i=1;i<4;i++)t[k++]=dg[i];
    while(t[k-1]=='0')k--;if(t[k-1]=='.')k--;
    t[k++]='e';if(e<0){t[k++]='-';e=-e;}
    if(e>=10)t[k++]='0'+e/10;t[k++]='0'+e%10;t[k]=0;
  }
  cat(s,t);
}
static double parse(const char *s){
  double v=0,sg=1,f=0.1;int ex=0,es=1;bool dec=false;
  if(*s=='-'){sg=-1;s++;}
  for(;*s&&*s!='e';s++){
    if(*s=='.'){dec=true;continue;}
    if(*s<'0'||*s>'9')continue;
    if(dec){v+=(*s-'0')*f;f/=10;}else v=v*10+(*s-'0');
  }
  if(*s=='e'){s++;if(*s=='-'){es=-1;s++;}for(;*s;s++)if(*s>='0'&&*s<='9')ex=ex*10+(*s-'0');}
  while(ex-->0)v=es>0?v*10:v/10;
  return sg*v;
}

/* ---------- ecran ---------- */
static void rect(int x,int y,int w,int h,uint16_t c){eadk_display_push_rect_uniform((eadk_rect_t){x,y,w,h},c);}
static void txt(const char *s,int x,int y,bool big,uint16_t fg,uint16_t bg){eadk_display_draw_string(s,(eadk_point_t){x,y},big,fg,bg);}
static void header(const char *t){
  rect(0,0,320,240,C_BG);rect(0,0,320,24,C_HEAD);txt(t,6,3,true,C_INK,C_HEAD);
}

/* ---------- clavier ---------- */
enum{K_NONE=-1,K_UP=100,K_DOWN,K_LEFT,K_RIGHT,K_OK,K_BACK,K_DEL,K_DOT,K_MINUS,K_EE};
static int getkey(void){
  static const int keys[]={eadk_key_up,eadk_key_down,eadk_key_left,eadk_key_right,eadk_key_ok,eadk_key_exe,eadk_key_back,
    eadk_key_backspace,eadk_key_dot,eadk_key_minus,eadk_key_ee,
    eadk_key_zero,eadk_key_one,eadk_key_two,eadk_key_three,eadk_key_four,eadk_key_five,eadk_key_six,eadk_key_seven,eadk_key_eight,eadk_key_nine};
  static const int codes[]={K_UP,K_DOWN,K_LEFT,K_RIGHT,K_OK,K_OK,K_BACK,K_DEL,K_DOT,K_MINUS,K_EE,0,1,2,3,4,5,6,7,8,9};
  for(;;){
    eadk_keyboard_state_t s=eadk_keyboard_scan();
    int r=K_NONE;
    for(unsigned i=0;i<sizeof(keys)/sizeof(keys[0]);i++)if(eadk_keyboard_key_down(s,keys[i])){r=codes[i];break;}
    if(r!=K_NONE){
      for(int t=0;t<40&&eadk_keyboard_scan();t++)eadk_timing_msleep(10);
      eadk_timing_msleep(60);
      return r;
    }
    eadk_timing_msleep(15);
  }
}

/* ---------- menus ---------- */
static int menu(const char *title,const char *const *items,int n,int sel){
  int top=0;
  for(;;){
    header(title);
    if(sel<top)top=sel;if(sel>=top+8)top=sel-7;
    for(int i=top;i<n&&i<top+8;i++){
      int y=28+(i-top)*26;bool s=i==sel;
      if(s)rect(0,y,320,26,C_SEL);
      txt(items[i],10,y+4,true,s?C_BG:C_INK,s?C_SEL:C_BG);
    }
    int k=getkey();
    if(k==K_UP)sel=(sel+n-1)%n;
    else if(k==K_DOWN)sel=(sel+1)%n;
    else if(k==K_OK||k==K_RIGHT)return sel;
    else if(k==K_BACK||k==K_LEFT)return -1;
    else if(k>=1&&k<=9&&k<=n)return k-1;
  }
}

/* ---------- moteur des calculateurs ---------- */
#define MAXF 7
#define LW 48
typedef struct{char l[6][LW];int n;}Out;
static void L(Out *o,const char *a,double x,const char *u){
  if(o->n>=6)return;char *p=o->l[o->n++];p=cat(p,a);char b[24];b[0]=0;fmt(x,b);p=cat(p,b);cat(p,u);}
static void T(Out *o,const char *a){if(o->n<6)cat(o->l[o->n++],a);}
typedef void(*Fn)(const double *v,Out *o);
typedef struct{const char *title;const char *formula;int n;const char *lab[MAXF];const char *def[MAXF];Fn f;}Calc;

static void runcalc(const Calc *c){
  char buf[MAXF][16];int sel=0;bool fresh=true;
  for(int i=0;i<c->n;i++){char *d=buf[i];const char *s=c->def[i];while(*s)*d++=*s++;*d=0;}
  for(;;){
    header(c->title);
    txt(c->formula,6,28,false,C_FORM,C_BG);
    int y=44;
    for(int i=0;i<c->n;i++){
      bool s=i==sel;
      if(s)rect(0,y,320,16,C_SOFT);
      txt(c->lab[i],6,y+1,false,C_INK,s?C_SOFT:C_BG);
      rect(196,y,118,15,s?C_SEL:C_SOFT);
      txt(buf[i],200,y+1,false,s?C_BG:C_INK,s?C_SEL:C_SOFT);
      y+=16;
    }
    y+=4;rect(0,y,320,2,C_HEAD);y+=5;
    double v[MAXF];for(int i=0;i<c->n;i++)v[i]=parse(buf[i]);
    Out o;o.n=0;for(int i=0;i<6;i++)o.l[i][0]=0;
    c->f(v,&o);
    for(int i=0;i<o.n&&y+14<=226;i++){txt(o.l[i],6,y,false,C_RES,C_BG);y+=15;}
    txt("EXE: champ suivant    BACK: retour",2,226,false,0x7BEF,C_BG);
    int k=getkey();
    char *b=buf[sel];int len=0;while(b[len])len++;
    if(k==K_BACK)return;
    if(k==K_UP){sel=(sel+c->n-1)%c->n;fresh=true;}
    else if(k==K_DOWN||k==K_OK){sel=(sel+1)%c->n;fresh=true;}
    else if(k==K_DEL){if(fresh){b[0]=0;fresh=false;}else if(len)b[len-1]=0;}
    else if(k==K_MINUS){if(fresh){b[0]='-';b[1]=0;fresh=false;}
      else if(len&&b[len-1]=='e'&&len<14){b[len]='-';b[len+1]=0;}
      else if(b[0]=='-'){for(int i=0;i<len;i++)b[i]=b[i+1];}
      else if(len<14){for(int i=len;i>=0;i--)b[i+1]=b[i];b[0]='-';}}
    else if((k>=0&&k<=9)||k==K_DOT||k==K_EE){
      char ch=k==K_DOT?'.':(k==K_EE?'e':'0'+k);
      if(fresh){b[0]=0;len=0;fresh=false;if(ch=='e'){b[0]='1';len=1;}}
      if(len<14){b[len]=ch;b[len+1]=0;}
    }
  }
}

/* ---------- les calculs ---------- */
static void f_vchrono(const double *v,Out *o){
  double d=v[0]*v[1]/100,t=2*v[2]/1000;
  L(o,"distance reelle = ",d," m");L(o,"2.dt = ",t," s");
  L(o,"v = ",d/t," m/s");
  if(v[3]>0)L(o,"fleche = v/echelle = ",d/t/v[3]," cm");
}
static void f_achrono(const double *v,Out *o){
  double t=2*v[1]/1000;L(o,"2.dt = ",t," s");L(o,"a = dv/(2dt) = ",v[0]/t," m/s2");
  if(v[2]>0)L(o,"fleche = a/echelle = ",v[0]/t/v[2]," cm");
}
static void f_eq2d(const double *v,Out *o){
  double t=v[6];
  double x=v[0]*t*t+v[1]*t+v[2],y=v[3]*t*t+v[4]*t+v[5];
  double vx=2*v[0]*t+v[1],vy=2*v[3]*t+v[4],ax=2*v[0],ay=2*v[3];
  char s[LW],b[16],*p;
  p=cat(s,"vx=");b[0]=0;fmt(2*v[0],b);p=cat(p,b);p=cat(p,"t+");b[0]=0;fmt(v[1],b);p=cat(p,b);
  p=cat(p,"  vy=");b[0]=0;fmt(2*v[3],b);p=cat(p,b);p=cat(p,"t+");b[0]=0;fmt(v[4],b);cat(p,b);T(o,s);
  p=cat(s,"G(");b[0]=0;fmt(x,b);p=cat(p,b);p=cat(p," ; ");b[0]=0;fmt(y,b);p=cat(p,b);cat(p,")");T(o,s);
  p=cat(s,"v(");b[0]=0;fmt(vx,b);p=cat(p,b);p=cat(p," ; ");b[0]=0;fmt(vy,b);p=cat(p,b);p=cat(p,")  |v|=");
  b[0]=0;fmt(rsqrt(vx*vx+vy*vy),b);p=cat(p,b);T(o,s);
  p=cat(s,"a(");b[0]=0;fmt(ax,b);p=cat(p,b);p=cat(p," ; ");b[0]=0;fmt(ay,b);p=cat(p,b);p=cat(p,")  |a|=");
  b[0]=0;fmt(rsqrt(ax*ax+ay*ay),b);p=cat(p,b);T(o,s);
}
static void f_eq1d(const double *v,Out *o){
  double t=v[4];
  L(o,"x(t) = ",v[0]*t*t*t+v[1]*t*t+v[2]*t+v[3]," m");
  char s[LW],b[16],*p;
  p=cat(s,"v=");b[0]=0;fmt(3*v[0],b);p=cat(p,b);p=cat(p,"t2+");b[0]=0;fmt(2*v[1],b);p=cat(p,b);
  p=cat(p,"t+");b[0]=0;fmt(v[2],b);cat(p,b);T(o,s);
  p=cat(s,"a=");b[0]=0;fmt(6*v[0],b);p=cat(p,b);p=cat(p,"t+");b[0]=0;fmt(2*v[1],b);cat(p,b);T(o,s);
  L(o,"v(t) = ",3*v[0]*t*t+2*v[1]*t+v[2]," m/s");
  L(o,"a(t) = ",6*v[0]*t+2*v[1]," m/s2");
}
static void f_poids(const double *v,Out *o){L(o,"P = m x g = ",v[0]*v[1]," N");T(o,"vertical, vers le bas, en G");}
static void f_masse(const double *v,Out *o){L(o,"m = P/g = ",v[0]/v[1]," kg");}
static void f_pfd(const double *v,Out *o){L(o,"a = SF/m = ",v[0]/v[1]," m/s2");T(o,"a meme direction et sens que SF");}
static void f_sf(const double *v,Out *o){L(o,"SF = m x a = ",v[0]*v[1]," N");}
static void f_fm(const double *v,Out *o){
  T(o,"PFD : Fm - f = m.a");L(o,"m.a = ",v[0]*v[1]," N");L(o,"Fm = m.a + f = ",v[0]*v[1]+v[2]," N");}
static void f_frein(const double *v,Out *o){
  T(o,"seule f horizontale : SF = f");L(o,"a = f/m = ",v[0]/v[1]," m/s2");T(o,"a oppose a v : ralenti");}
static void f_plan(const double *v,Out *o){
  double a=v[1]*DEG;
  L(o,"R = P.cos(a) = ",v[0]*rcos(a)," N");L(o,"T = P.sin(a) = ",v[0]*rsin(a)," N");
  T(o,"(corde // pente, sans frottement)");L(o,"T = R.tan(a) aussi = ",v[0]*rsin(a)," N");}
static void f_comp(const double *v,Out *o){
  double a=v[1]*DEG;L(o,"Fx = F.cos(a) = ",v[0]*rcos(a),"");L(o,"Fy = F.sin(a) = ",v[0]*rsin(a),"");}
static void f_norme(const double *v,Out *o){
  L(o,"F = rac(Fx2+Fy2) = ",rsqrt(v[0]*v[0]+v[1]*v[1]),"");
  L(o,"angle / axe x = ",ratan2(v[1],v[0])/DEG," deg");}
static void f_somme(const double *v,Out *o){
  double X=0,Y=0;for(int i=0;i<3;i++){X+=v[2*i]*rcos(v[2*i+1]*DEG);Y+=v[2*i]*rsin(v[2*i+1]*DEG);}
  char s[LW],b[16],*p;
  p=cat(s,"SFx=");b[0]=0;fmt(X,b);p=cat(p,b);p=cat(p,"  SFy=");b[0]=0;fmt(Y,b);cat(p,b);T(o,s);
  double F=rsqrt(X*X+Y*Y);L(o,"SF = ",F," N");L(o,"angle = ",ratan2(Y,X)/DEG," deg");
  if(v[6]>0)L(o,"a = SF/m = ",F/v[6]," m/s2");}
static void f_w(const double *v,Out *o){
  double w=v[0]*v[1]*rcos(v[2]*DEG);L(o,"W = F.AB.cos(a) = ",w," J");
  T(o,w>1e-9?"travail MOTEUR (0<a<90)":(w<-1e-9?"travail RESISTANT (90<a<180)":"travail NUL (a=90)"));}
static void f_wp(const double *v,Out *o){
  double w=v[0]*G*(v[1]-v[2]);L(o,"W(P) = m.g.(zA-zB) = ",w," J");
  T(o,w>0?"descente : moteur":(w<0?"montee : resistant":"meme hauteur : nul"));}
static void f_wf(const double *v,Out *o){L(o,"W(f) = -f.AB = ",-v[0]*v[1]," J");T(o,"toujours resistant (cos180=-1)");}
static void f_ec(const double *v,Out *o){
  double ms=v[1]/3.6;
  L(o,"Ec = 1/2.m.v2 = ",0.5*v[0]*v[1]*v[1]," J");
  L(o,"(si v etait en km/h: v=",ms," m/s)");L(o,"   Ec = ",0.5*v[0]*ms*ms," J");}
static void f_vec(const double *v,Out *o){
  double s=rsqrt(2*v[0]/v[1]);L(o,"v = rac(2Ec/m) = ",s," m/s");L(o,"v = ",s*3.6," km/h");}
static void f_ep(const double *v,Out *o){
  double ep=v[0]*G*v[1],ec=0.5*v[0]*v[2]*v[2];
  L(o,"Ep = m.g.h = ",ep," J");L(o,"Ec = 1/2.m.v2 = ",ec," J");L(o,"Em = Ec + Ep = ",ec+ep," J");}
static void f_tecf(const double *v,Out *o){
  double d=0.5*v[0]*(v[2]*v[2]-v[1]*v[1]);
  L(o,"dEc = 1/2.m(vB2-vA2) = ",d," J");T(o,"TEC: dEc = W(P)+W(R)+W(f) = -f.AB");
  if(v[3]>0)L(o,"f = -dEc/AB = ",-d/v[3]," N");}
static void f_tecv(const double *v,Out *o){
  double e=0.5*v[0]*v[1]*v[1]+v[2];
  L(o,"EcA = ",0.5*v[0]*v[1]*v[1]," J");L(o,"EcB = EcA + SW = ",e," J");
  if(e<0)T(o,"EcB<0 : arret avant B");else{double s=rsqrt(2*e/v[0]);L(o,"vB = ",s," m/s");L(o,"vB = ",s*3.6," km/h");}}
static void f_pw(const double *v,Out *o){L(o,"P = W/dt = ",v[0]/v[1]," W");L(o,"en ch : ",v[0]/v[1]/735," ch");}
static void f_wpt(const double *v,Out *o){L(o,"W = P x dt = ",v[0]*v[1]," J");}
static void f_pfv(const double *v,Out *o){L(o,"P = F x v = ",v[0]*v[1]," W");}
static void f_conv(const double *v,Out *o){
  L(o,"km/h -> m/s : ",v[0]/3.6," m/s");L(o,"m/s -> km/h : ",v[1]*3.6," km/h");
  L(o,"ch -> W : ",v[2]*735," W");L(o,"t -> kg : ",v[3]*1000," kg");L(o,"ms -> s : ",v[4]/1000," s");}
static void f_grue(const double *v,Out *o){
  double T_=v[0]*1000*G;
  T(o,"v cte : T = P (1ere loi)");L(o,"T = m.g = ",T_," N");
  L(o,"W(T) = T.h = ",T_*v[1]," J");L(o,"P = W/dt = ",T_*v[1]/v[2]," W");}
static void f_drag(const double *v,Out *o){
  double P=v[0]*735,W=P*v[1],s=rsqrt(2*W/v[2]);
  L(o,"P = ",P," W");L(o,"W = P.dt = ",W," J");L(o,"Ec = W (TEC, depart 0) = ",W," J");
  L(o,"v = rac(2Ec/m) = ",s," m/s");L(o,"v = ",s*3.6," km/h");}

static const Calc CINE[]={
  {"Vitesse (chrono)","vi = G(i-1)G(i+1) / (2.dt)",4,{"G(i-1)G(i+1) en cm","echelle (1=reel)","dt en ms","1 cm <-> (m/s)"},{"3.7","1","20","0.3"},f_vchrono},
  {"Accel. (chrono)","ai = (v(i+1)-v(i-1)) / (2.dt)",3,{"dv en m/s","dt en ms","1 cm <-> (m/s2)"},{"0.5","20","0.1"},f_achrono},
  {"Eq. horaires 2D","x=at2+bt+c  y=dt2+et+f  ->  derivee",7,{"x: a (t2)","x: b (t)","x: c","y: d (t2)","y: e (t)","y: f","t (s)"},{"2","0","5","0","3","2","1"},f_eq2d},
  {"Eq. horaire x(t)","x=at3+bt2+ct+d  v=dx/dt  a=dv/dt",5,{"a (t3)","b (t2)","c (t)","d","t (s)"},{"-0.667","10","0","0","5"},f_eq1d},
};
static const Calc FORC[]={
  {"Poids","P = m x g",2,{"m en kg","g en N/kg"},{"91","9.81"},f_poids},
  {"Masse","m = P / g",2,{"P en N","g en N/kg"},{"893","9.81"},f_masse},
  {"PFD : a","SF = m.a  donc  a = SF/m",2,{"SF en N","m en kg"},{"1.5","2"},f_pfd},
  {"PFD : SF","SF = m.a",2,{"m en kg","a en m/s2"},{"850","2.5"},f_sf},
  {"Force motrice","Fm - f = m.a",3,{"m en kg","a en m/s2","f en N"},{"850","2.5","250"},f_fm},
  {"Freinage (peniche)","a = f / m",2,{"f en N","m en kg"},{"1300","300000"},f_frein},
  {"Plan incline","R = P.cos(a)   T = P.sin(a)",2,{"P en N","angle a (deg)"},{"893","23"},f_plan},
  {"Composantes","Fx = F.cos(a)   Fy = F.sin(a)",2,{"F","angle / axe x (deg)"},{"1500","20"},f_comp},
  {"Norme et angle","F = rac(Fx2 + Fy2)",2,{"Fx","Fy"},{"3","4"},f_norme},
  {"Somme de forces","angles / axe x horizontal",7,{"F1","angle 1","F2","angle 2","F3 (0 si rien)","angle 3","m kg (0=pas)"},{"1","90","1","-90","1.5","180","2"},f_somme},
};
static const Calc ENER[]={
  {"Travail","W = F x AB x cos(a)",3,{"F en N","AB en m","angle a (deg)"},{"1500","5000","20"},f_w},
  {"Travail du poids","W(P) = m.g.(zA - zB)",3,{"m en kg","zA en m","zB en m"},{"3000","0","12"},f_wp},
  {"Travail frottement","W(f) = -f x AB",2,{"f en N","AB en m"},{"8.6","5"},f_wf},
  {"Energie cinetique","Ec = 1/2 x m x v2",2,{"m en kg","v (m/s)"},{"78","9"},f_ec},
  {"Vitesse depuis Ec","v = racine(2.Ec / m)",2,{"Ec en J","m en kg"},{"1450e6","1900000"},f_vec},
  {"Ep et Em","Ep = m.g.h   Em = Ec + Ep",3,{"m en kg","h en m","v en m/s"},{"5","1","0"},f_ep},
  {"TEC -> frottement","EcB - EcA = somme des W",4,{"m en kg","vA en m/s","vB en m/s","AB en m"},{"5","6.944","5.556","5"},f_tecf},
  {"TEC -> vitesse","EcB = EcA + somme W",3,{"m en kg","vA en m/s","somme W en J"},{"5","6.944","-43"},f_tecv},
};
static const Calc PUIS[]={
  {"Puissance","P = W / dt",2,{"W (ou E) en J","dt en s"},{"352800","20"},f_pw},
  {"Energie / travail","W = P x dt",2,{"P en W","dt en s"},{"882000","4"},f_wpt},
  {"Puissance F.v","P = F x v",2,{"F en N","v en m/s"},{"1000","10"},f_pfv},
  {"Conversions","km/h /3.6   ch x735   t x1000",5,{"km/h","m/s","ch","tonnes","ms"},{"25","10","1200","3","20"},f_conv},
  {"Ex: grue","v cte: T=P  W=T.h  P=W/dt",3,{"m en tonnes","h en m","dt en s"},{"3","12","20"},f_grue},
  {"Ex: dragster","W=P.dt  Ec=W  v=rac(2Ec/m)",3,{"P en ch","dt en s","m en kg"},{"1200","4","800"},f_drag},
};

static void calcmenu(const char *t,const Calc *c,int n){
  const char *items[12];for(int i=0;i<n;i++)items[i]=c[i].title;
  int s=0;for(;;){s=menu(t,items,n,s);if(s<0)return;runcalc(&c[s]);}
}

/* ---------- cours ---------- */
typedef struct{const char *t;const char *l[16];}Page;
static const Page COURS[]={
 {"Vecteur vitesse",{"v = dOG/dt  (derivee de la position)","vx = dx/dt   vy = dy/dt","Norme : v = racine(vx2 + vy2)  en m/s","Direction : TANGENTE a la trajectoire","Sens : celui du mouvement","","Chronophotographie :","  vi = G(i-1)G(i+1) / (2 x dt)","  (on prend les 2 points AUTOUR de Gi)","","Echelle : longueur = valeur / echelle","ex: 0,92 m/s avec 1cm<->0,3 -> 3,1 cm",0}},
 {"Vecteur acceleration",{"a = dv/dt  (derivee de la vitesse)","ax = dvx/dt   ay = dvy/dt  en m/s2","","Chronophotographie :","  dv = v(i+1) - v(i-1)  (construction:","  on trace v(i+1) puis on ajoute -v(i-1))","  ai = dv / (2 x dt)","","Derivees a connaitre :","  (cte)' = 0     (at)' = a","  (at2)' = 2at   (at3)' = 3at2","ex: x=2t2+5 -> vx=4t -> ax=4",0}},
 {"Types de mouvement",{"Rectiligne : trajectoire = droite","Uniforme : norme de v constante","MRU : v constant (vecteur) -> a = 0","Accelere : v augmente","   a et v dans le MEME sens","Ralenti : v diminue","   a et v de sens OPPOSES","MRUA : a constante","   v = a.t + v0","   x = 1/2.a.t2 + v0.t + x0","Courbes : x(t) droite = uniforme","x(t) parabole = accelere ou ralenti",0}},
 {"Les forces",{"4 caracteristiques : point d'application,","direction, sens, norme (en newton N)","Poids P = m x g   (g = 9,81 N/kg)","  vertical, vers le BAS, applique en G","Reaction R du support :","  PERPENDICULAIRE au support","  (si pas de frottement)","Tension T d'un fil : le long du fil","Frottement f : oppose au mouvement","Projections (a = angle avec x) :","  Fx = F.cos(a)   Fy = F.sin(a)","Plan incline : R=P.cos(a) T=P.sin(a)",0}},
 {"Lois de Newton",{"1ere loi (principe d'inertie) :","Dans un referentiel galileen,","SF = 0  <=> repos OU mouvement","rectiligne uniforme (et reciproquement)","On dit que les forces se compensent","","2e loi (principe fondamental","de la dynamique, PFD) :","  SF = m x a","  a a la meme direction et le meme","  sens que la resultante SF","","3e loi : A sur B = - (B sur A)",0}},
 {"Resultante nulle ?",{"Train en ligne droite, v cte : OUI","Livre immobile sur une table : OUI","Moto qui demarre : NON (v augmente)","F1 dans un virage : NON","   (la direction de v change)","Balle qui ralentit : NON","","Methode : immobile ou MRU -> SF = 0","sinon SF = m.a (non nul)","","Batman immobile pendu : T = P","Batman au sol : R = P",0}},
 {"Travail d'une force",{"W(F) = F x AB x cos(a)   en joules J","a = angle entre F et le deplacement AB","","0 <= a < 90 : cos>0, W>0 : MOTEUR","a = 90 : W = 0 : NUL","90 < a <= 180 : cos<0, W<0 : RESISTANT","","W(R) = 0  (R perpendiculaire)","W(f) = -f x AB  (cos 180 = -1)","W(P) = m.g.(zA - zB)","  ne depend PAS du chemin suivi","  descente : moteur / montee : resistant",0}},
 {"Energies",{"Energie cinetique : Ec = 1/2.m.v2","  m en kg, v en m/s, Ec en J","  v double -> Ec x 4","Energie potentielle : Ep = m.g.h","Energie mecanique : Em = Ec + Ep","","Theoreme de l'energie cinetique :","  EcB - EcA = somme des W(A->B)","  (travaux de TOUTES les forces)","Sans frottement : Em se conserve","Avec frottement : Em diminue","f = -dEc / AB (si seul f travaille)",0}},
 {"Puissance",{"P = W / dt = E / dt","  P en watts W, W en J, dt en s","P = F x v  (force dans le sens de v)","1 ch = 735 W","1 kWh = 3,6 x 10^6 J","","Conversions pieges :","  km/h -> m/s : diviser par 3,6","  t -> kg : x1000    g -> kg : /1000","  ms -> s : /1000    cm -> m : /100","  MJ = 10^6 J   kJ = 1000 J","Calculatrice en mode DEGRES !",0}},
};

static void cours(void){
  const char *items[12];int n=sizeof(COURS)/sizeof(COURS[0]);
  for(int i=0;i<n;i++)items[i]=COURS[i].t;
  int s=0;
  for(;;){
    s=menu("Cours",items,n,s);if(s<0)return;
    for(;;){
      header(COURS[s].t);
      for(int i=0;COURS[s].l[i];i++)txt(COURS[s].l[i],6,30+i*15,false,C_INK,C_BG);
      txt("<- -> : fiche suivante   BACK : retour",2,226,false,0x7BEF,C_BG);
      int k=getkey();
      if(k==K_BACK)break;
      if(k==K_RIGHT||k==K_DOWN||k==K_OK)s=(s+1)%n;
      if(k==K_LEFT||k==K_UP)s=(s+n-1)%n;
    }
  }
}

/* ---------- QCM ---------- */
typedef struct{const char *q;const char *r[3];int ok;}Q;
static const Q QS[]={
 {"Livre immobile sur une table : SF ?",{"nulle","vers le bas","vers le haut"},0},
 {"F1 dans un virage a vitesse cte :",{"SF nulle","SF non nulle","a = 0"},1},
 {"Le PFD s'ecrit :",{"SF = m.a","SF = m.v","SF = a/m"},0},
 {"Unite du travail :",{"watt (W)","joule (J)","newton (N)"},1},
 {"Unite de la puissance :",{"joule","watt","N.s"},1},
 {"Travail d'une force perpendiculaire :",{"positif","nul","negatif"},1},
 {"Travail des frottements :",{"moteur","nul","resistant"},2},
 {"Travail du poids en montee :",{"moteur","resistant","nul"},1},
 {"Energie cinetique :",{"m.g.h","1/2.m.v2","m.v"},1},
 {"Si v double, Ec est multipliee par :",{"2","4","1/2"},1},
 {"TEC : EcB - EcA =",{"somme des travaux","somme des forces","P x dt"},0},
 {"Mouvement ralenti : a et v sont",{"de meme sens","de sens opposes","perpendiculaires"},1},
 {"Acceleration constante :",{"MRU","MRUA","circulaire"},1},
 {"x(t) = 3t + 2 : mouvement",{"uniforme","accelere","ralenti"},0},
 {"Le vecteur vitesse est",{"perpendiculaire a la traj.","tangent a la trajectoire","vers le centre"},1},
 {"a =",{"dx/dt","dv/dt","v/x"},1},
 {"Vitesse en chronophoto :",{"GiGi+1 / dt","G(i-1)G(i+1) / (2dt)","Gi / dt"},1},
 {"90 km/h =",{"25 m/s","324 m/s","90 m/s"},0},
 {"Poids pour m = 80 kg :",{"785 N","80 N","8,15 N"},0},
 {"Reaction R sans frottement :",{"toujours verticale","perpendiculaire au support","parallele au support"},1},
 {"Repos ou MRU <=>",{"SF = 0","SF = m.g","a non nulle"},0},
 {"Puissance moyenne :",{"P = W x dt","P = W / dt","P = dt / W"},1},
 {"1 ch =",{"735 W","1000 W","100 W"},0},
 {"W(P) depend",{"du chemin","de zA - zB","de la vitesse"},1},
 {"x = 2t2 + 5 donne vx =",{"4t","2t","4t + 5"},0},
 {"a et SF ont",{"meme direction et sens","sens opposes","aucun lien"},0},
 {"Sur un plan incline (a), R =",{"P.cos(a)","P.sin(a)","P.tan(a)"},0},
 {"cos(180) vaut",{"0","1","-1"},2},
 {"Ep = ",{"m.g.h","1/2.m.v2","m.a"},0},
 {"Sans frottement, Em est",{"conservee","nulle","toujours croissante"},0},
};
static void qcm(void){
  int n=sizeof(QS)/sizeof(QS[0]),score=0,N=10;
  int used[64]={0};
  for(int k=0;k<N;k++){
    int i;do{i=eadk_random()%n;}while(used[i]);used[i]=1;
    header("QCM");
    char s[40],b[8],*p=cat(s,"Question ");b[0]=0;fmt(k+1,b);p=cat(p,b);p=cat(p," / 10    score ");b[0]=0;fmt(score,b);cat(p,b);
    txt(s,6,30,false,0x7BEF,C_BG);
    txt(QS[i].q,6,52,false,C_INK,C_BG);
    for(int j=0;j<3;j++){char r[48];r[0]='1'+j;r[1]=')';r[2]=' ';r[3]=0;cat(r+3,QS[i].r[j]);txt(r,16,84+j*28,true,C_INK,C_BG);}
    txt("Reponds avec 1, 2 ou 3",6,200,false,0x7BEF,C_BG);
    int a;do{a=getkey();if(a==K_BACK)return;}while(a<1||a>3);
    bool ok=a-1==QS[i].ok;if(ok)score++;
    rect(0,180,320,60,C_BG);
    txt(ok?"JUSTE !":"FAUX",6,184,true,ok?C_RES:C_BAD,C_BG);
    if(!ok){char r[60];cat(cat(r,"Reponse : "),QS[i].r[QS[i].ok]);txt(r,6,206,false,C_INK,C_BG);}
    txt("EXE : suite",220,226,false,0x7BEF,C_BG);
    getkey();
  }
  header("QCM termine");
  char s[30],b[8];b[0]=0;fmt(score,b);cat(cat(cat(s,"Score : "),b)," / 10");
  txt(s,60,90,true,C_INK,C_BG);
  txt(score>=8?"Bravo, c'est solide !":(score>=5?"Pas mal, revois les fiches":"Relis le cours et recommence"),40,130,false,C_INK,C_BG);
  getkey();
}

int main(int argc,char *argv[]){
  static const char *const M[]={"1 Cinematique","2 Forces et Newton","3 Travail et energie","4 Puissance + exos","5 Cours (fiches)","6 QCM entrainement"};
  int s=0;
  for(;;){
    s=menu("Physique - Chap 6 et 7",M,6,s);
    if(s<0)return 0;
    if(s==0)calcmenu("Cinematique",CINE,sizeof(CINE)/sizeof(CINE[0]));
    if(s==1)calcmenu("Forces et Newton",FORC,sizeof(FORC)/sizeof(FORC[0]));
    if(s==2)calcmenu("Travail et energie",ENER,sizeof(ENER)/sizeof(ENER[0]));
    if(s==3)calcmenu("Puissance + exos",PUIS,sizeof(PUIS)/sizeof(PUIS[0]));
    if(s==4)cours();
    if(s==5)qcm();
  }
}
