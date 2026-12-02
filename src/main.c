#include <eadk.h>
#include <stdint.h>
#include <stdbool.h>

const char eadk_app_name[] __attribute__((section(".rodata.eadk_app_name"))) = "Physique";
const uint32_t eadk_api_level __attribute__((section(".rodata.eadk_api_level"))) = 0;

/* ================= couleurs (RGB565) ================= */
#define C_BG     0xFFFF
#define C_INK    0x18E3
#define C_HEAD   0x19D2
#define C_ACC    0xF524
#define C_SOFT   0xEF9E
#define C_SEL    0x2B7D
#define C_RESBG  0xE7BD
#define C_RES    0x1BE7
#define C_FORMBG 0xFFBA
#define C_FORM   0x8AC0
#define C_BAD    0xD984
#define C_BADBG  0xFE79
#define C_GREY   0x6B90
#define C_PURP   0x79FC
#define C_TEAL   0x0CD4

/* ================= maths (sans libm) ================= */
#define PI 3.14159265358979323846
#define DEG (PI/180)
#define G 9.81
static double rsqrt(double x){if(x<=0)return 0;double r=x>1?x:1;for(int i=0;i<80;i++)r=0.5*(r+x/r);return r;}
static double rsin(double x){
  long long k=(long long)(x/(2*PI));x-=k*2*PI;
  if(x>PI)x-=2*PI;
  if(x<-PI)x+=2*PI;
  double t=x,s=x;for(int n=1;n<20;n++){t*=-x*x/((2*n)*(2*n+1));s+=t;}return s;}
static double rcos(double x){return rsin(x+PI/2);}
static double ratan(double x){
  if(x<0)return -ratan(-x);
  if(x>1)return PI/2-ratan(1/x);
  int h=0;while(x>0.2){x=x/(1+rsqrt(1+x*x));h++;}
  double t=x,s=x;for(int n=1;n<25;n++){t*=-x*x;s+=t/(2*n+1);}
  while(h--)s*=2;
  return s;}
static double ratan2(double y,double x){
  if(x>0)return ratan(y/x);
  if(x<0)return y>=0?ratan(y/x)+PI:ratan(y/x)-PI;
  return y>0?PI/2:(y<0?-PI/2:0);}

/* ================= texte ================= */
static char *cat(char *d,const char *s){while(*s)*d++=*s++;*d=0;return d;}
static int glyphs(const char *s){int n=0;for(;*s;s++)if((*s&0xC0)!=0x80)n++;return n;}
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
    while(t[k-1]=='0')k--;
    if(t[k-1]=='.')k--;
    t[k++]='e';if(e<0){t[k++]='-';e=-e;}
    if(e>=10)t[k++]='0'+e/10;
    t[k++]='0'+e%10;t[k]=0;
  }
  cat(s,t);
}
static char *num(char *p,double x){char b[24];b[0]=0;fmt(x,b);return cat(p,b);}
static char *inum(char *p,int x){char b[12];int i=11;b[i]=0;if(x<0){*p++='-';x=-x;}do{b[--i]='0'+x%10;x/=10;}while(x&&i>0);return cat(p,b+i);}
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

/* ================= ecran ================= */
static void rect(int x,int y,int w,int h,uint16_t c){eadk_display_push_rect_uniform((eadk_rect_t){x,y,w,h},c);}
static void txt(const char *s,int x,int y,bool big,uint16_t fg,uint16_t bg){eadk_display_draw_string(s,(eadk_point_t){x,y},big,fg,bg);}
static void header(const char *t){
  rect(0,0,320,240,C_BG);
  rect(0,0,320,26,C_HEAD);rect(0,26,320,2,C_ACC);
  txt(t,8,4,true,C_BG,C_HEAD);
}
static void footer(const char *h){rect(0,224,320,16,C_SOFT);txt(h,5,225,false,C_GREY,C_SOFT);}
/* ecrit un texte sur plusieurs lignes (coupure aux espaces) */
static int wrap(const char *s,int x,int y,int maxc,uint16_t fg,uint16_t bg){
  char line[64];
  while(*s){
    int n=0,last=-1,g=0,i=0;
    while(s[i]&&g<maxc){if(s[i]==' ')last=i;if((s[i]&0xC0)!=0x80)g++;i++;}
    if(s[i]&&last>0)n=last;else n=i;
    for(int k=0;k<n&&k<63;k++)line[k]=s[k];line[n<63?n:63]=0;
    txt(line,x,y,false,fg,bg);y+=15;
    s+=n;while(*s==' ')s++;
  }
  return y;
}

/* ================= clavier ================= */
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
      eadk_timing_msleep(50);
      return r;
    }
    eadk_timing_msleep(15);
  }
}

/* ================= page de texte (cours / aide) =================
   '#' titre de section, '>' formule encadree, sinon texte normal */
static int count(const char *const *L){int n=0;while(L[n])n++;return n;}
static int page(const char *title,const char *const *L,const char *foot){
  int n=count(L),top=0,per=12;
  for(;;){
    header(title);
    int y=31;
    for(int i=top;i<n&&i<top+per;i++){
      const char *s=L[i];
      if(s[0]=='#'){rect(0,y,320,15,C_SOFT);rect(0,y,4,15,C_ACC);txt(s+1,9,y,false,C_HEAD,C_SOFT);}
      else if(s[0]=='>'){rect(6,y,308,15,C_FORMBG);txt(s+1,12,y,false,C_FORM,C_FORMBG);}
      else txt(s,8,y,false,C_INK,C_BG);
      y+=16;
    }
    if(n>per){
      int h=190*per/n,yy=31+(190-h)*top/(n-per);
      rect(316,31,3,190,C_SOFT);rect(316,yy,3,h,C_SEL);
    }
    footer(foot);
    int k=getkey();
    if(k==K_BACK)return 0;
    if(k==K_DOWN){if(top+per<n)top+=per-1;else return 2;}
    if(k==K_UP){if(top>0){top-=per-1;if(top<0)top=0;}else return 3;}
    if(k==K_RIGHT||k==K_OK)return 1;
    if(k==K_LEFT)return -1;
  }
}

/* ================= menus ================= */
static int menu(const char *title,const char *const *items,const char *const *subs,const uint16_t *cols,int n,int sel,const char *foot){
  int rh=subs?34:26,per=subs?5:6,top=0;
  for(;;){
    header(title);
    if(sel<top)top=sel;
    if(sel>=top+per)top=sel-per+1;
    for(int i=top;i<n&&i<top+per;i++){
      int y=30+(i-top)*(rh+4);bool s=i==sel;
      uint16_t bg=s?C_SEL:C_SOFT,fg=s?C_BG:C_INK;
      rect(6,y,308,rh,bg);
      uint16_t bc=cols?cols[i]:C_ACC;
      rect(6,y,30,rh,bc);
      char nb[3];nb[0]=i<9?'1'+i:'0'+(i+1)/10;nb[1]=i<9?0:'0'+(i+1)%10;nb[2]=0;
      txt(nb,i<9?16:11,y+(rh-18)/2,true,C_BG,bc);
      txt(items[i],44,subs?y+1:y+4,true,fg,bg);
      if(subs)txt(subs[i],44,y+19,false,s?C_BG:C_GREY,bg);
    }
    if(n>per){char m[16],*p=m;p=inum(p,top+1);p=cat(p,"-");p=inum(p,top+per<n?top+per:n);p=cat(p,"/");inum(p,n);txt(m,262,6,false,C_BG,C_HEAD);}
    footer(foot);
    int k=getkey();
    if(k==K_UP)sel=(sel+n-1)%n;
    else if(k==K_DOWN)sel=(sel+1)%n;
    else if(k==K_OK||k==K_RIGHT)return sel;
    else if(k==K_BACK||k==K_LEFT)return -1;
    else if(k>=1&&k<=9&&k<=n)return k-1;
  }
}

/* ================= calculateurs ================= */
#define MAXF 7
#define LW 64
typedef struct{char l[5][LW];int n;}Out;
static char *R(Out *o){return o->n<5?o->l[o->n++]:o->l[4];}
typedef void(*Fn)(const double *v,Out *o);
typedef struct{const char *title;const char *formula;int n;const char *lab[MAXF];const char *def[MAXF];Fn f;const char *const *help;}Calc;

static void runcalc(const Calc *c){
  char buf[MAXF][16];int sel=0;bool fresh=true;
  for(int i=0;i<c->n;i++){char *d=buf[i];const char *s=c->def[i];while(*s)*d++=*s++;*d=0;}
  for(;;){
    header(c->title);
    rect(0,28,320,20,C_FORMBG);txt(c->formula,8,31,false,C_FORM,C_FORMBG);
    int rh=c->n>4?16:18,y=52;
    for(int i=0;i<c->n;i++){
      bool s=i==sel;
      if(s){rect(0,y-1,320,rh,C_SOFT);rect(0,y-1,3,rh,C_SEL);}
      txt(c->lab[i],8,y+(rh-16)/2,false,C_INK,s?C_SOFT:C_BG);
      rect(192,y,122,rh-2,s?C_SEL:C_SOFT);
      char show[20];char *p=cat(show,buf[i]);if(s&&!fresh)cat(p,"_");
      txt(show,197,y+(rh-16)/2,false,s?C_BG:C_INK,s?C_SEL:C_SOFT);
      y+=rh;
    }
    double v[MAXF];for(int i=0;i<c->n;i++)v[i]=parse(buf[i]);
    Out o;o.n=0;for(int i=0;i<5;i++)o.l[i][0]=0;
    c->f(v,&o);
    y+=3;
    rect(0,y,320,222-y,C_RESBG);rect(0,y,320,2,C_RES);
    y+=4;
    if(o.n>0){txt(o.l[0],8,y,true,C_RES,C_RESBG);y+=20;}
    for(int i=1;i<o.n&&y+14<=222;i++){txt(o.l[i],8,y,false,C_INK,C_RESBG);y+=15;}
    footer("OK: champ suivant  ->: explication  BACK");
    int k=getkey();
    char *b=buf[sel];int len=0;while(b[len])len++;
    if(k==K_BACK)return;
    if(k==K_RIGHT){page(c->title,c->help,"BACK/<-: retour au calcul   v: suite");continue;}
    if(k==K_UP){sel=(sel+c->n-1)%c->n;fresh=true;}
    else if(k==K_DOWN||k==K_OK){sel=(sel+1)%c->n;fresh=true;}
    else if(k==K_LEFT){fresh=true;}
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

/* ---------- fonctions de calcul ---------- */
static void f_vchrono(const double *v,Out *o){
  double d=v[0]*v[1]/100,t=2*v[2]/1000,s=d/t;char *p;
  p=cat(R(o),"v = ");p=num(p,s);cat(p," m/s");
  p=cat(R(o),"v = ");p=num(p,d);p=cat(p," m / ");p=num(p,t);cat(p," s");
  if(v[3]>0){p=cat(R(o),"Fleche : ");p=num(p,s);p=cat(p," / ");p=num(p,v[3]);p=cat(p," = ");p=num(p,s/v[3]);cat(p," cm");}
}
static void f_achrono(const double *v,Out *o){
  double t=2*v[1]/1000,a=v[0]/t;char *p;
  p=cat(R(o),"a = ");p=num(p,a);cat(p," m/s2");
  p=cat(R(o),"a = ");p=num(p,v[0]);p=cat(p," / ");p=num(p,t);cat(p," (dv / 2dt)");
  if(v[2]>0){p=cat(R(o),"Fleche : ");p=num(p,a/v[2]);cat(p," cm, placee en Gi");}
}
static void f_eq2d(const double *v,Out *o){
  double t=v[6],x=v[0]*t*t+v[1]*t+v[2],y=v[3]*t*t+v[4]*t+v[5];
  double vx=2*v[0]*t+v[1],vy=2*v[3]*t+v[4],ax=2*v[0],ay=2*v[3];char *p;
  p=cat(R(o),"|v| = ");p=num(p,rsqrt(vx*vx+vy*vy));p=cat(p," m/s  |a| = ");p=num(p,rsqrt(ax*ax+ay*ay));cat(p," m/s2");
  p=cat(R(o),"G(");p=num(p,x);p=cat(p," ; ");p=num(p,y);p=cat(p,")  v(");p=num(p,vx);p=cat(p," ; ");p=num(p,vy);p=cat(p,")  a(");
  p=num(p,ax);p=cat(p," ; ");p=num(p,ay);cat(p,")");
  p=cat(R(o),"vx = ");p=num(p,2*v[0]);p=cat(p,"t + ");p=num(p,v[1]);p=cat(p,"   vy = ");p=num(p,2*v[3]);p=cat(p,"t + ");num(p,v[4]);
}
static void f_eq1d(const double *v,Out *o){
  double t=v[4];char *p;
  p=cat(R(o),"v = ");p=num(p,3*v[0]*t*t+2*v[1]*t+v[2]);cat(p," m/s");
  p=cat(R(o),"x = ");p=num(p,v[0]*t*t*t+v[1]*t*t+v[2]*t+v[3]);p=cat(p," m    a = ");p=num(p,6*v[0]*t+2*v[1]);cat(p," m/s2");
  p=cat(R(o),"v(t) = ");p=num(p,3*v[0]);p=cat(p,"t^2 + ");p=num(p,2*v[1]);p=cat(p,"t + ");num(p,v[2]);
  p=cat(R(o),"a(t) = ");p=num(p,6*v[0]);p=cat(p,"t + ");num(p,2*v[1]);
  cat(R(o),v[0]!=0?"a varie : PAS unif. accelere":"a constante : mouvement unif. varie");
}
static void f_poids(const double *v,Out *o){
  double P=v[0]*v[1];char *p;
  p=cat(R(o),"P = ");p=num(p,P);cat(p," N");
  p=cat(R(o),"P = m x g = ");p=num(p,v[0]);p=cat(p," x ");num(p,v[1]);
  if(v[2]>0){p=cat(R(o),"Fleche : ");p=num(p,P);p=cat(p," / ");p=num(p,v[2]);p=cat(p," = ");p=num(p,P/v[2]);cat(p," cm");}
  cat(R(o),"Vertical, vers le bas, applique en G");
}
static void f_masse(const double *v,Out *o){char *p=cat(R(o),"m = ");p=num(p,v[0]/v[1]);cat(p," kg");p=cat(R(o),"m = P / g = ");p=num(p,v[0]);p=cat(p," / ");num(p,v[1]);}
static void f_pfd(const double *v,Out *o){
  char *p=cat(R(o),"a = ");p=num(p,v[0]/v[1]);cat(p," m/s2");
  p=cat(R(o),"a = SF / m = ");p=num(p,v[0]);p=cat(p," / ");num(p,v[1]);
  cat(R(o),"a a la meme direction et le meme sens que SF");}
static void f_sf(const double *v,Out *o){
  char *p=cat(R(o),"SF = ");p=num(p,v[0]*v[1]);cat(p," N");
  p=cat(R(o),"SF = m x a = ");p=num(p,v[0]);p=cat(p," x ");num(p,v[1]);}
static void f_fm(const double *v,Out *o){
  double ma=v[0]*v[1];char *p;
  p=cat(R(o),"Fm = ");p=num(p,ma+v[2]);cat(p," N");
  cat(R(o),"PFD horizontal : Fm - f = m.a");
  p=cat(R(o),"m.a = ");p=num(p,v[0]);p=cat(p," x ");p=num(p,v[1]);p=cat(p," = ");p=num(p,ma);cat(p," N");
  p=cat(R(o),"Fm = m.a + f = ");p=num(p,ma);p=cat(p," + ");num(p,v[2]);
  p=cat(R(o),"Poids : P = m.g = ");p=num(p,v[0]*G);cat(p," N");}
static void f_frein(const double *v,Out *o){
  double a=v[0]/v[1];char *p;
  p=cat(R(o),"a = ");p=num(p,a);cat(p," m/s2");
  p=cat(R(o),"a = f / m = ");p=num(p,v[0]);p=cat(p," / ");num(p,v[1]);
  if(v[2]>0){p=cat(R(o),"Fleche : ");p=num(p,a/v[2]);cat(p," cm");}
  cat(R(o),"a oppose au mouvement : ralenti");}
static void f_plan(const double *v,Out *o){
  double a=v[1]*DEG,T=v[0]*rsin(a),Rr=v[0]*rcos(a);char *p;
  p=cat(R(o),"T = ");p=num(p,T);p=cat(p," N  R = ");p=num(p,Rr);cat(p," N");
  p=cat(R(o),"T = P.sin(a) = ");p=num(p,v[0]);p=cat(p," x sin(");p=num(p,v[1]);cat(p,")");
  p=cat(R(o),"R = P.cos(a) = ");p=num(p,v[0]);p=cat(p," x cos(");p=num(p,v[1]);cat(p,")");
  p=cat(R(o),"Verif : T = R.tan(a) = ");num(p,Rr*rsin(a)/rcos(a));}
static void f_comp(const double *v,Out *o){
  double a=v[1]*DEG;char *p;
  p=cat(R(o),"Fx=");p=num(p,v[0]*rcos(a));p=cat(p," Fy=");num(p,v[0]*rsin(a));
  p=cat(R(o),"Fx = F.cos(a) = ");p=num(p,v[0]);p=cat(p," x cos(");p=num(p,v[1]);cat(p,")");
  p=cat(R(o),"Fy = F.sin(a) = ");p=num(p,v[0]);p=cat(p," x sin(");p=num(p,v[1]);cat(p,")");}
static void f_norme(const double *v,Out *o){
  char *p=cat(R(o),"F = ");num(p,rsqrt(v[0]*v[0]+v[1]*v[1]));
  cat(R(o),"F = racine(Fx^2 + Fy^2)");
  p=cat(R(o),"Angle avec l'axe x : ");p=num(p,ratan2(v[1],v[0])/DEG);cat(p," deg");}
static void f_somme(const double *v,Out *o){
  double X=0,Y=0;for(int i=0;i<3;i++){X+=v[2*i]*rcos(v[2*i+1]*DEG);Y+=v[2*i]*rsin(v[2*i+1]*DEG);}
  double F=rsqrt(X*X+Y*Y);char *p;
  p=cat(R(o),"SF = ");p=num(p,F);cat(p," N");
  p=cat(R(o),"SFx = ");p=num(p,X);p=cat(p,"  SFy = ");p=num(p,Y);p=cat(p,"  angle ");num(p,ratan2(Y,X)/DEG);
  if(v[6]>0){p=cat(R(o),"a = SF / m = ");p=num(p,F/v[6]);cat(p," m/s2");}}
static void f_w(const double *v,Out *o){
  double w=v[0]*v[1]*rcos(v[2]*DEG);char *p;
  p=cat(R(o),"W = ");p=num(p,w);cat(p," J");
  p=cat(R(o),"W = ");p=num(p,v[0]);p=cat(p," x ");p=num(p,v[1]);p=cat(p," x cos(");p=num(p,v[2]);cat(p,")");
  cat(R(o),w>1e-9?"Travail MOTEUR (0 <= a < 90)":(w<-1e-9?"Travail RESISTANT (90 < a <= 180)":"Travail NUL (a = 90)"));}
static void f_wp(const double *v,Out *o){
  double w=v[0]*G*(v[1]-v[2]);char *p;
  p=cat(R(o),"W(P) = ");p=num(p,w);cat(p," J");
  p=cat(R(o),"W(P) = m.g.(zA-zB) = ");p=num(p,v[0]);p=cat(p," x 9.81 x ");num(p,v[1]-v[2]);
  cat(R(o),w>0?"Descente : travail moteur":(w<0?"Montee : travail resistant":"Meme hauteur : travail nul"));}
static void f_wf(const double *v,Out *o){
  char *p=cat(R(o),"W(f) = ");p=num(p,-v[0]*v[1]);cat(p," J");
  p=cat(R(o),"W(f) = -f x AB = -");p=num(p,v[0]);p=cat(p," x ");num(p,v[1]);
  cat(R(o),"Toujours resistant (cos 180 = -1)");}
static void f_ec(const double *v,Out *o){
  double s=v[2]>0?v[2]/3.6:v[1];char *p;
  p=cat(R(o),"Ec = ");p=num(p,0.5*v[0]*s*s);cat(p," J");
  if(v[2]>0){p=cat(R(o),"v = ");p=num(p,v[2]);p=cat(p," / 3.6 = ");p=num(p,s);cat(p," m/s");}
  p=cat(R(o),"Ec = 0.5 x ");p=num(p,v[0]);p=cat(p," x ");p=num(p,s);cat(p,"^2");}
static void f_vec(const double *v,Out *o){
  double s=rsqrt(2*v[0]/v[1]);char *p;
  p=cat(R(o),"v = ");p=num(p,s*3.6);cat(p," km/h");
  p=cat(R(o),"v = racine(2Ec/m) = ");p=num(p,s);cat(p," m/s");
  cat(R(o),"puis x 3.6 pour avoir des km/h");}
static void f_ep(const double *v,Out *o){
  double ep=v[0]*G*v[1],ec=0.5*v[0]*v[2]*v[2];char *p;
  p=cat(R(o),"Em = ");p=num(p,ec+ep);cat(p," J");
  p=cat(R(o),"Ep = m.g.h = ");p=num(p,ep);cat(p," J");
  p=cat(R(o),"Ec = 1/2.m.v^2 = ");p=num(p,ec);cat(p," J");}
static void f_tecf(const double *v,Out *o){
  double a=v[1]/3.6,b=v[2]/3.6,d=0.5*v[0]*(b*b-a*a);char *p;
  p=cat(R(o),"f = ");if(v[3]>0)p=num(p,-d/v[3]);cat(p," N");
  p=cat(R(o),"vA = ");p=num(p,a);p=cat(p," m/s   vB = ");p=num(p,b);cat(p," m/s");
  p=cat(R(o),"dEc = 1/2.m(vB^2-vA^2) = ");p=num(p,d);cat(p," J");
  cat(R(o),"TEC : dEc = W(f) = -f.AB");
  cat(R(o),"donc f = -dEc / AB");}
static void f_tecv(const double *v,Out *o){
  double e=0.5*v[0]*v[1]*v[1]+v[2];char *p;
  if(e<0){cat(R(o),"Arret avant B");p=cat(R(o),"EcB = EcA + SW < 0");return;}
  double s=rsqrt(2*e/v[0]);
  p=cat(R(o),"vB = ");p=num(p,s);p=cat(p," m/s");
  p=cat(R(o),"vB = ");p=num(p,s*3.6);cat(p," km/h");
  p=cat(R(o),"EcA = ");p=num(p,0.5*v[0]*v[1]*v[1]);p=cat(p," J   EcB = ");p=num(p,e);cat(p," J");
  cat(R(o),"EcB = EcA + somme des W");}
static void f_pw(const double *v,Out *o){
  char *p=cat(R(o),"P = ");p=num(p,v[0]/v[1]);cat(p," W");
  p=cat(R(o),"P = W / dt = ");p=num(p,v[0]);p=cat(p," / ");num(p,v[1]);
  p=cat(R(o),"soit ");p=num(p,v[0]/v[1]/735);cat(p," ch");}
static void f_wpt(const double *v,Out *o){
  char *p=cat(R(o),"W = ");p=num(p,v[0]*v[1]);cat(p," J");
  p=cat(R(o),"W = P x dt = ");p=num(p,v[0]);p=cat(p," x ");num(p,v[1]);}
static void f_pfv(const double *v,Out *o){
  char *p=cat(R(o),"P = ");p=num(p,v[0]*v[1]);cat(p," W");
  p=cat(R(o),"P = F x v = ");p=num(p,v[0]);p=cat(p," x ");num(p,v[1]);}
static void f_conv(const double *v,Out *o){
  char *p;
  p=cat(R(o),"");p=num(p,v[0]);p=cat(p," km/h = ");p=num(p,v[0]/3.6);cat(p," m/s");
  p=cat(R(o),"");p=num(p,v[1]);p=cat(p," m/s = ");p=num(p,v[1]*3.6);cat(p," km/h");
  p=cat(R(o),"");p=num(p,v[2]);p=cat(p," ch = ");p=num(p,v[2]*735);cat(p," W");
  p=cat(R(o),"");p=num(p,v[3]);p=cat(p," t = ");p=num(p,v[3]*1000);cat(p," kg");
  p=cat(R(o),"");p=num(p,v[4]);p=cat(p," ms = ");p=num(p,v[4]/1000);cat(p," s");}
static void f_grue(const double *v,Out *o){
  double T=v[0]*1000*G,W=T*v[1];char *p;
  p=cat(R(o),"P = ");p=num(p,W/v[2]);cat(p," W");
  p=cat(R(o),"1) v cte donc T = P = m.g = ");p=num(p,T);cat(p," N");
  p=cat(R(o),"2) W(T) = T x h = ");p=num(p,W);cat(p," J");
  p=cat(R(o),"3) P = W / dt = ");p=num(p,W);p=cat(p," / ");num(p,v[2]);}
static void f_drag(const double *v,Out *o){
  double P=v[0]*735,W=P*v[1],s=rsqrt(2*W/v[2]);char *p;
  p=cat(R(o),"v = ");p=num(p,s*3.6);cat(p," km/h");
  p=cat(R(o),"1) P = ");p=num(p,v[0]);p=cat(p," x 735 = ");p=num(p,P);cat(p," W");
  p=cat(R(o),"2) W = P x dt = ");p=num(p,W);cat(p," J");
  p=cat(R(o),"3) TEC : Ec = W = ");p=num(p,W);cat(p," J");
  p=cat(R(o),"4) v = rac(2Ec/m) = ");p=num(p,s);cat(p," m/s");}

/* ---------- explications de chaque calcul ---------- */
#define H(...) ((const char *const[]){__VA_ARGS__,0})
static const Calc CINE[]={
 {"Vitesse (chrono)","vi = G(i-1)G(i+1) / (2 x dt)",4,{"G(i-1)G(i+1) en cm","Echelle (1 = reel)","dt en ms","Fleche : 1 cm = ? m/s"},{"3.7","1","20","0.3"},f_vchrono,
  H("#A quoi ca sert ?","Trouver la vitesse au point Gi d'une","chronophotographie (points tous les dt).",
    "#Methode en 4 etapes","1. Mesure la distance entre le point","   AVANT Gi et le point APRES Gi.","2. Convertis en metres : cm / 100.",
    "3. Convertis dt en secondes : ms / 1000.","4. Divise par 2 x dt.",">vi = G(i-1)G(i+1) / (2 x dt)",
    "#Pourquoi 2 x dt ?","Entre le point avant et le point apres,","il s'ecoule DEUX intervalles de temps.",
    "#Caracteristiques du vecteur v","- origine : le point Gi","- direction : tangente a la trajectoire","- sens : celui du mouvement","- longueur : v / echelle",
    "#Exemple (ta feuille, point G2)","G1G3 = 3,7 cm et dt = 20 ms",">v2 = 0,037 / 0,040 = 0,92 m/s",">fleche : 0,92 / 0,3 = 3,1 cm")},
 {"Acceleration (chrono)","ai = (v(i+1) - v(i-1)) / (2 x dt)",3,{"dv mesure en m/s","dt en ms","Fleche : 1 cm = ? m/s2"},{"0.02","20","0.1"},f_achrono,
  H("#A quoi ca sert ?","Trouver l'acceleration au point Gi","d'une chronophotographie.",
    "#Methode","1. Trace v(i+1) et v(i-1) (deja donnes","   ou calcules avec la vitesse).","2. Construis dv = v(i+1) - v(i-1) :",
    "   depuis un meme point, trace v(i+1),","   puis ajoute -v(i-1) (meme longueur,","   sens inverse) au bout de la fleche.",
    "3. Mesure dv en cm, convertis-le en m/s","   avec l'echelle des vitesses.","4. Divise par 2 x dt (en secondes).",
    ">ai = dv / (2 x dt)    en m/s2",
    "#Le vecteur a","- origine : Gi","- meme direction et sens que dv","- longueur : a / echelle",
    "#Astuce","Si dv est vers l'interieur de la courbe,","la trajectoire tourne de ce cote.")},
 {"Equations horaires","x=a.t^2+b.t+c   y=d.t^2+e.t+f",7,{"x : a (devant t^2)","x : b (devant t)","x : c","y : d (devant t^2)","y : e (devant t)","y : f","t en s"},{"2","0","5","0","3","2","1"},f_eq2d,
  H("#Le principe","La vitesse est la DERIVEE de la position.","L'acceleration : derivee de la vitesse.",
    ">vx = dx/dt     ax = dvx/dt",">vy = dy/dt     ay = dvy/dt",
    "#Derivees a connaitre",">(a.t^2)' = 2a.t   (b.t)' = b   (c)' = 0",
    "#Exemple (ta feuille)","x = 2t^2 + 5   ->  vx = 4t  ->  ax = 4","y = 3t + 2     ->  vy = 3   ->  ay = 0",
    "A t = 0 : G(5 ; 2), v(0 ; 3)","A t = 1 : G(7 ; 5), v(4 ; 3)",
    "#Norme d'un vecteur",">|v| = racine(vx^2 + vy^2)","v(4 ; 3) : |v| = racine(16 + 9) = 5 m/s",
    "#Comment remplir","Mets 0 pour un terme absent.","Ex : y = 3t + 2  ->  d=0, e=3, f=2",
    "#Tracer","Place G(t), puis trace v depuis G","(ex : 1 cm pour 1 m/s).")},
 {"Equation x(t) en t^3","x = a.t^3 + b.t^2 + c.t + d",5,{"a (devant t^3)","b (devant t^2)","c (devant t)","d","t en s"},{"-0.667","10","0","0","5"},f_eq1d,
  H("#Quand l'utiliser ?","Quand x(t) contient un t^3, comme","l'exercice de la Formule 1.",
    "#Derivees",">(a.t^3)' = 3a.t^2",">v(t) = 3a.t^2 + 2b.t + c",">a(t) = 6a.t + 2b",
    "#Exemple Formule 1","x = 10t^2 - 0,667t^3","v = 20t - 2,001t^2","a = 20 - 4,002t",
    "#Uniformement accelere ?","Il faut que a soit CONSTANTE.","Ici a depend de t -> NON.",
    "#Resultats F1","a(0) = 20 m/s2 ;  a(5) = 0 environ","v(5) = 50 m/s = 180 km/h","x(5) = 167 m parcourus")},
};
static const Calc FORC[]={
 {"Poids","P = m x g",3,{"m en kg","g en N/kg","Fleche : 1 cm = ? N"},{"91","9.81","300"},f_poids,
  H("#Le poids P","Force exercee par la Terre sur l'objet.","- point d'application : G",
    "- direction : verticale","- sens : vers le bas","- norme : P = m x g (en newtons N)",
    ">P = m x g    avec g = 9,81 N/kg",
    "#Attention aux unites","m en kg ! 3 tonnes = 3000 kg","Lego Batman : 3 g = 0,003 kg",
    "#Exemple Adam West","m = 91 kg  ->  P = 91 x 9,81 = 893 N",">fleche : 893 / 300 = 3 cm")},
 {"Masse depuis le poids","m = P / g",2,{"P en N","g en N/kg"},{"893","9.81"},f_masse,
  H("#Formule",">m = P / g","On isole m dans P = m x g.","#Exemple","893 N / 9,81 = 91 kg")},
 {"PFD : trouver a","Somme des forces = m x a",2,{"Somme des forces (N)","m en kg"},{"1.5","2"},f_pfd,
  H("#2e loi de Newton (PFD)",">SF = m x a","SF = somme (resultante) des forces.",
    "#Methode","1. Fais le bilan des forces.","2. Additionne-les (vecteurs !) -> SF.","3. a = SF / m.",
    "#Le vecteur a","Meme direction et meme sens que SF.","Echelle : longueur = a / echelle.",
    "#Exercice 4 (forces sur M, m = 2 kg)","a. F1 et F2 opposees : SF = 1 N",">a = 1 / 2 = 0,5 m/s2",
    "c. SF = 2,5 N  ->  a = 1,25 m/s2",
    "#Si SF = 0","Alors a = 0 : repos ou MRU (1ere loi).")},
 {"PFD : trouver SF","Somme des forces = m x a",2,{"m en kg","a en m/s2"},{"850","2.5"},f_sf,
  H("#Formule",">SF = m x a","Sert quand on connait le mouvement","(donc a) et qu'on cherche les forces.")},
 {"Force motrice (voiture)","Fm - f = m x a",3,{"m en kg","a en m/s2","f frottements en N"},{"850","2.5","250"},f_fm,
  H("#Bilan des forces (exercice 5)","- P : poids, vertical vers le bas","- R : reaction de la route, vers le haut",
    "- Fm : force motrice, vers l'avant","- f : frottements, vers l'arriere",
    "#Vertical","P et R se compensent (P = R).","#Horizontal (PFD)",">Fm - f = m x a",">donc Fm = m x a + f",
    "#Exemple","m = 850 kg, a = 2,5 m/s2, f = 250 N","m.a = 2125 N",">Fm = 2125 + 250 = 2375 N",
    "#Schema","a et SF : meme sens (vers l'avant).")},
 {"Freinage (peniche)","a = f / m",3,{"f en N","m en kg","Fleche : 1 cm = ? m/s2"},{"1300","300000","0.001"},f_frein,
  H("#Bilan des forces","- P : poids, vers le bas","- Pi : poussee d'Archimede, vers le haut","- f : frottement, oppose au mouvement",
    "#Resultante","P et Pi se compensent.","Il ne reste que f :  SF = f",">a = f / m",
    "#Attention","300 tonnes = 300 000 kg !",
    "#Exemple","a = 1300 / 300000 = 0,0043 m/s2",">fleche : 0,0043 / 0,001 = 4,3 cm",
    "a est oppose a v : la peniche ralentit.")},
 {"Plan incline","T = P.sin(a)    R = P.cos(a)",2,{"P en N","angle a en degres"},{"893","23"},f_plan,
  H("#Situation (Batman a 23 degres)","Batman immobile sur un plan incline,","sans frottement, corde // a la pente.",
    "#Forces","- P vertical vers le bas","- R perpendiculaire au plan","- T le long de la corde (vers le haut)",
    "#Immobile -> 1ere loi",">P + R + T = 0 (vecteurs)",
    "#En projetant",">R = P x cos(a)",">T = P x sin(a)",">T = R x tan(a)",
    "#Exemple","P = 893 N, a = 23 deg","R = 822 N et T = 349 N",
    "#Methode graphique","Trace P, puis R au bout, puis ferme le","triangle : le 3e cote donne T.",
    "Le calcul est plus PRECIS que le dessin.")},
 {"Composantes","Fx = F.cos(a)    Fy = F.sin(a)",2,{"F (norme)","angle avec l'axe x (deg)"},{"1500","20"},f_comp,
  H("#Projeter une force","a = angle entre la force et l'axe x.",">Fx = F x cos(a)",">Fy = F x sin(a)",
    "#Signes","Vers la gauche : Fx negatif.","Vers le bas : Fy negatif.",
    "Ex : poids P -> Px = 0, Py = -P",
    "#Calculatrice","Mode DEGRES obligatoire !","(Cette appli travaille en degres.)")},
 {"Norme et angle","F = racine(Fx^2 + Fy^2)",2,{"Fx","Fy"},{"3","4"},f_norme,
  H("#Norme d'un vecteur",">F = racine(Fx^2 + Fy^2)","C'est le theoreme de Pythagore.","#Exemple","Fx = 3 et Fy = 4  ->  F = 5")},
 {"Somme de forces","angles mesures depuis l'axe x",7,{"F1 (N)","angle de F1","F2 (N)","angle de F2","F3 (N, 0 si rien)","angle de F3","m en kg (0 = rien)"},{"1","90","1","-90","1.5","180","2"},f_somme,
  H("#Additionner des forces","On additionne les composantes :",">SFx = F1x + F2x + F3x",">SFy = F1y + F2y + F3y",">SF = racine(SFx^2 + SFy^2)",
    "#Angles","0 = vers la droite    90 = vers le haut","180 = vers la gauche  -90 = vers le bas",
    "#Puis le PFD",">a = SF / m",
    "#Methode graphique","Mets les fleches bout a bout : la","resultante va du debut a la fin.")},
};
static const Calc ENER[]={
 {"Travail d'une force","W = F x AB x cos(a)",3,{"F en N","AB en m","angle F / AB (deg)"},{"1500","5000","20"},f_w,
  H("#Formule",">W = F x AB x cos(a)    en joules J","a = angle entre la force et le deplacement.",
    "#Signe du travail","0 <= a < 90   : W > 0  MOTEUR","a = 90       : W = 0  NUL","90 < a <= 180 : W < 0  RESISTANT",
    "#Moteur ou resistant ?","Moteur : la force aide le mouvement.","Resistant : elle le freine.",
    "#Attention","AB en metres : 5 km = 5000 m !",
    "#Exercice 6 (peniche tiree)","F = 1500 N, AB = 5000 m, a = 20 deg",">W = 1500 x 5000 x cos 20 = 7,05e6 J")},
 {"Travail du poids","W(P) = m x g x (zA - zB)",3,{"m en kg","altitude zA en m","altitude zB en m"},{"3000","0","12"},f_wp,
  H("#Formule",">W(P) = m x g x (zA - zB)","zA = hauteur de depart, zB = d'arrivee.",
    "Il ne depend PAS du chemin suivi,","seulement de la difference de hauteur.",
    "#Signe","Descente (zA > zB) : moteur","Montee (zA < zB) : resistant",
    "Horizontal : nul (cos 90 = 0)",
    "#Exemple grue","3 t monte de 12 m :","W(P) = 3000 x 9,81 x (-12) = -353 kJ")},
 {"Travail des frottements","W(f) = -f x AB",2,{"f en N","AB en m"},{"8.6","5"},f_wf,
  H("#Formule",">W(f) = f x AB x cos(180) = -f x AB","Les frottements sont opposes au","mouvement : a = 180 et cos = -1.","Ce travail est TOUJOURS resistant.",
    "#Piege","Ne pas ecrire W(f) = 0 !","(cos 180 = -1, pas 0)")},
 {"Energie cinetique","Ec = 1/2 x m x v^2",3,{"m en kg","v en m/s","ou v en km/h (0 = non)"},{"78","0","32.4"},f_ec,
  H("#Formule",">Ec = 1/2 x m x v^2   en joules J","m en kg, v en m/s.",
    "#Si v est en km/h","Divise par 3,6 pour avoir des m/s.","(Dans cette appli, remplis le 3e champ.)",
    "#A retenir","v double -> Ec x 4 (v au carre).",
    "#Exercice 9 (Mbappe)","m = 78 kg, v = 32,4 km/h = 9 m/s",">Ec = 0,5 x 78 x 81 = 3159 J")},
 {"Vitesse depuis Ec","v = racine(2 x Ec / m)",2,{"Ec en J","m en kg"},{"1450e6","1900000"},f_vec,
  H("#Formule",">v = racine(2 x Ec / m)","On isole v dans Ec = 1/2 m v^2.",
    "#Unites","Ec en J : 1450 MJ = 1450e6 J","m en kg : 1900 t = 1 900 000 kg",
    "Tape 1450e6 avec la touche x10^x.",
    "#Exercice 9 (train)",">v = 39,1 m/s = 141 km/h")},
 {"Ep et Em","Ep = m.g.h      Em = Ec + Ep",3,{"m en kg","h en m","v en m/s"},{"5","1","0"},f_ep,
  H("#Energie potentielle",">Ep = m x g x h","h = hauteur par rapport a la reference.",
    "#Energie mecanique",">Em = Ec + Ep",
    "#Conservation","Sans frottement : Em reste constante.","Avec frottements : Em diminue.")},
 {"TEC : frottement","EcB - EcA = somme des W",4,{"m en kg","vA en km/h","vB en km/h","AB en m"},{"5","25","20","5"},f_tecf,
  H("#Theoreme de l'energie cinetique",">EcB - EcA = somme des W(A->B)",
    "#Methode (chariot, Chap 7)","1. Bilan : P, R, f sur AB horizontal.","2. W(P) = 0 et W(R) = 0 (perpendic.)","3. W(f) = -f x AB",
    "4. Calcule vA et vB en m/s (/3,6).","5. dEc = 1/2 m (vB^2 - vA^2)",">-f x AB = dEc  donc  f = -dEc / AB",
    "#Exemple","m = 5 kg, 25 km/h -> 20 km/h, AB = 5 m","dEc = -43,4 J",">f = 43,4 / 5 = 8,7 N",
    "#Question 1","La vitesse diminue entre A et B a","cause des frottements (W(f) < 0).")},
 {"TEC : vitesse finale","EcB = EcA + somme des W",3,{"m en kg","vA en m/s","somme des W en J"},{"800","0","3528000"},f_tecv,
  H("#Formule",">EcB = EcA + somme des W",">vB = racine(2 x EcB / m)",
    "#Depart arrete","vA = 0  donc  EcB = somme des W.",
    "#Exemple dragster","W = 3 528 000 J, m = 800 kg",">v = 94 m/s = 338 km/h")},
};
static const Calc PUIS[]={
 {"Puissance","P = W / dt",2,{"W ou E en J","dt en s"},{"352800","20"},f_pw,
  H("#Formule",">P = W / dt      en watts W","W en joules, dt en secondes.","#Conversions","1 ch = 735 W   1 kW = 1000 W")},
 {"Energie depuis P","W = P x dt",2,{"P en W","dt en s"},{"882000","4"},f_wpt,
  H("#Formule",">W = P x dt","Si la puissance est moyenne,","l'energie fournie vaut P x dt.")},
 {"Puissance P = F.v","P = F x v",2,{"F en N","v en m/s"},{"1000","10"},f_pfv,
  H("#Formule",">P = F x v","Valable si la force est dans le sens","du mouvement et v constante.")},
 {"Conversions","km/h, ch, tonnes, ms",5,{"km/h -> m/s","m/s -> km/h","ch -> W","tonnes -> kg","ms -> s"},{"25","10","1200","3","20"},f_conv,
  H("#A connaitre par coeur",">km/h -> m/s : divise par 3,6",">m/s -> km/h : multiplie par 3,6",">1 ch = 735 W",">1 t = 1000 kg     1 g = 0,001 kg",">1 ms = 0,001 s   1 cm = 0,01 m",">1 MJ = 1e6 J     1 kJ = 1000 J")},
 {"Exo 8 : la grue","v cte -> T = P,  W = T.h,  P = W/dt",3,{"m en tonnes","hauteur h en m","duree dt en s"},{"3","12","20"},f_grue,
  H("#1) Bilan des forces","- P : poids, vers le bas","- T : traction du cable, vers le haut",
    "Vitesse constante en ligne droite ->","1ere loi : les forces se compensent.",">T = P = m x g = 29 430 N",
    "#2) Travail de T","T est dans le sens du deplacement :",">W(T) = T x h = 353 160 J",
    "#3) Puissance moyenne",">P = W / dt = 17 658 W (17,7 kW)")},
 {"Exo 10 : le dragster","W = P.dt -> Ec = W -> v",3,{"Puissance en ch","duree dt en s","masse en kg"},{"1200","4","800"},f_drag,
  H("#1) Convertir",">1200 ch x 735 = 882 000 W",
    "#2) Travail du moteur",">W = P x dt = 882 000 x 4 = 3 528 000 J",
    "#3) Energie cinetique","Depart arrete, sans frottement : TEC",">Ec = W = 3 528 000 J",
    "#4) Vitesse",">v = racine(2 x Ec / m) = 93,9 m/s",">x 3,6 = 338 km/h")},
};

static void calcmenu(const char *t,const Calc *c,int n){
  const char *items[12],*subs[12];
  for(int i=0;i<n;i++){items[i]=c[i].title;subs[i]=c[i].formula;}
  int s=0;for(;;){s=menu(t,items,subs,0,n,s,"OK: ouvrir   BACK: retour");if(s<0)return;runcalc(&c[s]);}
}

/* ================= cours ================= */
typedef struct{const char *t;const char *const *l;}Page;
static const Page COURS[]={
 {"Vecteur vitesse",H("#Definition",">v = dOG/dt  (derivee de la position)",">vx = dx/dt     vy = dy/dt","Unite : m/s",
   "#Caracteristiques","- origine : le point G","- direction : TANGENTE a la trajectoire","- sens : celui du mouvement",">- norme : v = racine(vx^2 + vy^2)",
   "#Chronophotographie",">vi = G(i-1)G(i+1) / (2 x dt)","On mesure entre le point d'avant et","le point d'apres (2 intervalles).",
   "#Representer","Longueur de la fleche = v / echelle.","Ex : 0,92 m/s avec 1 cm = 0,3 m/s","-> 3,1 cm")},
 {"Acceleration",H("#Definition",">a = dv/dt  (derivee de la vitesse)",">ax = dvx/dt    ay = dvy/dt","Unite : m/s2",
   "#Chronophotographie",">ai = (v(i+1) - v(i-1)) / (2 x dt)","Construction : on trace v(i+1), puis","on ajoute -v(i-1) au bout.",
   "#Derivees utiles",">(cte)' = 0       (a.t)' = a",">(a.t^2)' = 2a.t   (a.t^3)' = 3a.t^2",
   "#Exemple","x = 2t^2 + 5 -> vx = 4t -> ax = 4","y = 3t + 2  -> vy = 3  -> ay = 0")},
 {"Types de mouvement",H("#Trajectoire","Rectiligne : une droite.","Curviligne / circulaire : une courbe.",
   "#Vitesse","Uniforme : la valeur de v est constante.","Accelere : v augmente.","Ralenti : v diminue.",
   "#Avec l'acceleration",">Accelere : a et v dans le MEME sens",">Ralenti : a et v de sens OPPOSES",">MRU : vecteur v constant, a = 0",
   "#MRUA (a constante)",">v = a.t + v0",">x = 1/2.a.t^2 + v0.t + x0",
   "#Lire les courbes (exercice 3)","x(t) droite : uniforme","x(t) courbe qui monte de + en + vite :","   accelere",
   "x(t) courbe qui s'aplatit : ralenti","a(t) = 0 : uniforme","a(t) > 0 constante : accelere (si v > 0)")},
 {"Les forces",H("#Un vecteur force a 4 caracteristiques","- point d'application (G)","- direction (horizontale, verticale...)",
   "- sens (haut, bas, gauche, droite)","- norme en newtons (N) = longueur",
   "#Le poids",">P = m x g    g = 9,81 N/kg","Vertical, vers le bas, applique en G.",
   "#Reaction du support R","Perpendiculaire au support","(s'il n'y a pas de frottement).",
   "#Tension d'un fil T","Le long du fil, vers le point d'attache.",
   "#Frottements f","Opposes au mouvement.",
   "#Echelle","Longueur (cm) = valeur / echelle","Ex : 893 N avec 1 cm = 300 N -> 3 cm")},
 {"Lois de Newton",H("#1ere loi : principe d'inertie","Dans un referentiel galileen :",">SF = 0  <=>  repos OU MRU",
   "On dit que les forces se compensent.","(Valable dans les deux sens.)",
   "#2e loi : principe fondamental (PFD)",">SF = m x a","a a la meme direction et le meme sens","que la resultante SF.",
   "Sert pour : accelere, ralenti, virage.",
   "#3e loi : actions reciproques",">F(A sur B) = - F(B sur A)",
   "#Methode d'exercice","1. Choisir le systeme.","2. Faire le bilan des forces.","3. Immobile/MRU ? -> SF = 0","   Sinon -> SF = m.a","4. Projeter sur x et y.")},
 {"SF nulle ou pas ?",H("#Exercice 1 corrige","a. Train en ligne droite, v constante :",">OUI, SF = 0 (MRU)",
   "b. Livre immobile sur une table :",">OUI, SF = 0 (repos)",
   "c. Moto qui demarre :",">NON, la vitesse augmente",
   "d. F1 dans un virage :",">NON, la direction de v change",
   "e. Balle qui roule jusqu'a l'arret :",">NON, la vitesse diminue",
   "#Batman","Pendu immobile : T = P (T vers le haut)","Au sol immobile : R = P","Py = -P et Ry = +R  -> -P + R = 0")},
 {"Projections",H("#Projeter une force",">Fx = F x cos(a)",">Fy = F x sin(a)","a = angle avec l'axe x.",
   "#Signes","Vers la gauche ou vers le bas : negatif.",
   "#Plan incline d'angle a (sans frott.)",">R = P x cos(a)",">T = P x sin(a)",">T = R x tan(a)",
   "Batman : P = 893 N, a = 23 deg","-> R = 822 N, T = 349 N",
   "#Graphique ou calcul ?","Le calcul est plus precis.","Le dessin depend de la precision","du trace et de la mesure.")},
 {"Travail",H("#Definition",">W(F) = F x AB x cos(a)   en joules J","a = angle entre F et le deplacement AB.",
   "#Signe","0 <= a < 90   : W > 0  moteur","a = 90       : W = 0  nul","90 < a <= 180 : W < 0  resistant",
   "#Cas a connaitre",">W(R) = 0   (R perpendiculaire)",">W(f) = -f x AB",">W(P) = m.g.(zA - zB)",
   "W(P) ne depend pas du chemin.","Descente : moteur / montee : resistant",
   "#Exercice 7 (voiture sur route plate)","W(P) = 0 et W(R) = 0 : nuls","W(F) = F x AB : moteur","W(f) = -f x AB : resistant")},
 {"Energies et TEC",H("#Energie cinetique",">Ec = 1/2 x m x v^2","m en kg, v en m/s, Ec en J.","v double -> Ec x 4.",
   "#Energie potentielle",">Ep = m x g x h",
   "#Energie mecanique",">Em = Ec + Ep","Sans frottements : Em se conserve.",
   "#Theoreme de l'energie cinetique",">EcB - EcA = somme des W(A->B)","On additionne les travaux de TOUTES","les forces entre A et B.",
   "#Methode","1. Bilan des forces","2. Travail de chacune","3. Calcul de dEc","4. On isole l'inconnue")},
 {"Puissance",H("#Puissance moyenne",">P = W / dt = E / dt","P en watts (W), W en J, dt en s.",
   ">P = F x v  (force dans le sens de v)",
   "#Conversions",">1 ch = 735 W",">1 kWh = 3,6e6 J",
   "#Pieges d'unites","km/h -> m/s : divise par 3,6","t -> kg : x 1000    g -> kg : / 1000",
   "ms -> s : / 1000    cm -> m : / 100","MJ = 1e6 J   kJ = 1000 J",
   "#Calculatrice","Toujours en mode DEGRES pour cos/sin.")},
};

static void cours(void){
  int n=sizeof(COURS)/sizeof(COURS[0]);
  const char *items[12];for(int i=0;i<n;i++)items[i]=COURS[i].t;
  int s=0;
  for(;;){
    s=menu("Cours - fiches",items,0,0,n,s,"OK: lire la fiche   BACK: retour");if(s<0)return;
    for(;;){
      int r=page(COURS[s].t,COURS[s].l,"v ^ : defiler  <- -> : fiche  BACK");
      if(r==0)break;
      if(r==1||r==2)s=(s+1)%n;
      if(r==-1||r==3)s=(s+n-1)%n;
    }
  }
}

/* ================= QCM ================= */
typedef struct{const char *q;const char *r[3];int ok;const char *why;}Q;
static const Q QS[]={
 {"Livre immobile sur une table : SF ?",{"Nulle","Vers le bas","Vers le haut"},0,"Immobile : 1ere loi, les forces se compensent (P = R)."},
 {"F1 dans un virage a vitesse constante :",{"SF nulle","SF non nulle","a = 0"},1,"La direction de v change : il y a une acceleration, donc SF non nulle."},
 {"Le principe fondamental s'ecrit :",{"SF = m.a","SF = m.v","SF = a / m"},0,"2e loi de Newton : somme des forces = masse x acceleration."},
 {"Unite du travail :",{"Watt (W)","Joule (J)","Newton (N)"},1,"Un travail est une energie : il s'exprime en joules."},
 {"Unite de la puissance :",{"Joule","Watt","N.s"},1,"P = W / dt : des joules par seconde = des watts."},
 {"Travail d'une force perpendiculaire :",{"Positif","Nul","Negatif"},1,"cos(90) = 0 donc W = 0. Ex : la reaction R."},
 {"Travail des frottements :",{"Moteur","Nul","Resistant"},2,"f est opposee au mouvement : W(f) = -f x AB < 0."},
 {"Travail du poids quand on monte :",{"Moteur","Resistant","Nul"},1,"zA < zB donc W(P) = m.g.(zA - zB) < 0."},
 {"Energie cinetique :",{"m.g.h","1/2.m.v^2","m.v"},1,"Ec = 1/2 m v^2 ; m.g.h est l'energie potentielle."},
 {"Si v double, Ec est multipliee par :",{"2","4","1/2"},1,"v est au carre : 2^2 = 4."},
 {"Theoreme de l'energie cinetique :",{"dEc = somme des W","dEc = somme des F","dEc = P x dt"},0,"EcB - EcA = somme des travaux de toutes les forces."},
 {"Mouvement ralenti : a et v sont",{"De meme sens","De sens opposes","Perpendiculaires"},1,"Si a est opposee a v, la vitesse diminue."},
 {"Acceleration constante :",{"MRU","MRUA","Circulaire"},1,"MRUA = mouvement rectiligne uniformement accelere."},
 {"x(t) = 3t + 2, le mouvement est",{"Uniforme","Accelere","Ralenti"},0,"v = dx/dt = 3 : constante, donc uniforme."},
 {"Le vecteur vitesse est",{"Perpendiculaire","Tangent","Vers le centre"},1,"Il est tangent a la trajectoire, dans le sens du mouvement."},
 {"L'acceleration est",{"dx/dt","dv/dt","v / x"},1,"a est la derivee de la vitesse par rapport au temps."},
 {"Vitesse en chronophotographie :",{"GiG(i+1) / dt","G(i-1)G(i+1)/2dt","Gi / dt"},1,"Distance entre le point d'avant et celui d'apres, sur 2 dt."},
 {"90 km/h =",{"25 m/s","324 m/s","90 m/s"},0,"90 / 3,6 = 25 m/s."},
 {"Poids d'une masse de 80 kg :",{"785 N","80 N","8,15 N"},0,"P = 80 x 9,81 = 785 N."},
 {"Reaction R sans frottement :",{"Verticale","Perpendic. au sol","Parallele au sol"},1,"Sans frottement, R est perpendiculaire a la surface."},
 {"Repos ou MRU est equivalent a",{"SF = 0","SF = m.g","a non nulle"},0,"C'est le principe d'inertie (1ere loi de Newton)."},
 {"Puissance moyenne :",{"P = W x dt","P = W / dt","P = dt / W"},1,"La puissance est une energie par unite de temps."},
 {"1 cheval-vapeur (ch) =",{"735 W","1000 W","100 W"},0,"Donnee du cours : 1 ch = 735 W."},
 {"Le travail du poids depend",{"Du chemin","De zA - zB","De la vitesse"},1,"W(P) = m.g.(zA - zB) : seule la hauteur compte."},
 {"x = 2t^2 + 5 donne vx =",{"4t","2t","4t + 5"},0,"(2t^2)' = 4t et (5)' = 0."},
 {"a et SF ont",{"Meme direction et sens","Sens opposes","Aucun lien"},0,"SF = m.a : ce sont des vecteurs colineaires de meme sens."},
 {"Plan incline d'angle a : R =",{"P.cos(a)","P.sin(a)","P.tan(a)"},0,"R est la composante de P perpendiculaire a la pente."},
 {"cos(180) vaut",{"0","1","-1"},2,"Une force opposee au mouvement a un travail negatif."},
 {"Ep =",{"m.g.h","1/2.m.v^2","m.a"},0,"Energie potentielle de pesanteur."},
 {"Sans frottements, Em est",{"Conservee","Nulle","Croissante"},0,"Em = Ec + Ep reste constante."},
 {"300 tonnes en kg :",{"3 000 kg","300 000 kg","30 000 kg"},1,"1 t = 1000 kg donc 300 x 1000."},
 {"Le vecteur a dans un virage pointe",{"Vers l'exterieur","Vers l'interieur","Vers l'arriere"},1,"Il pointe vers l'interieur de la courbe."},
};
static void qcm(void){
  int n=sizeof(QS)/sizeof(QS[0]),score=0,N=10;
  int used[64]={0};
  for(int k=0;k<N;k++){
    int i;do{i=eadk_random()%n;}while(used[i]);used[i]=1;
    char t[32],*p=cat(t,"QCM  ");p=inum(p,k+1);p=cat(p,"/10   score ");inum(p,score);
    int a=-1;
    for(int st=0;st<2;st++){
      header(t);
      rect(0,28,320,40,C_SOFT);
      wrap(QS[i].q,8,32,43,C_INK,C_SOFT);
      for(int j=0;j<3;j++){
        int y=74+j*36;uint16_t bg=C_SOFT,fg=C_INK;
        if(st==1&&j==QS[i].ok){bg=C_RESBG;fg=C_RES;}
        else if(st==1&&j==a){bg=C_BADBG;fg=C_BAD;}
        rect(8,y,304,30,bg);rect(8,y,30,30,st==1&&j==QS[i].ok?C_RES:(st==1&&j==a?C_BAD:C_HEAD));
        char nb[2]={'1'+j,0};txt(nb,18,y+6,true,C_BG,st==1&&j==QS[i].ok?C_RES:(st==1&&j==a?C_BAD:C_HEAD));
        txt(QS[i].r[j],46,y+6,glyphs(QS[i].r[j])<=26,fg,bg);
      }
      if(st==0){
        footer("Reponds avec 1, 2 ou 3      BACK: quitter");
        do{a=getkey();if(a==K_BACK)return;}while(a<1||a>3);
        a-=1;if(a==QS[i].ok)score++;
      }else{
        bool ok=a==QS[i].ok;
        rect(0,182,320,42,ok?C_RESBG:C_BADBG);
        txt(ok?"Juste !":"Faux",8,184,false,ok?C_RES:C_BAD,ok?C_RESBG:C_BADBG);
        wrap(QS[i].why,62,184,36,C_INK,ok?C_RESBG:C_BADBG);
        footer("OK : question suivante");
        getkey();
      }
    }
  }
  header("QCM termine");
  char s[30],*p=cat(s,"Score : ");p=inum(p,score);cat(p," / 10");
  rect(40,70,240,50,score>=5?C_RESBG:C_BADBG);
  txt(s,95,86,true,score>=5?C_RES:C_BAD,score>=5?C_RESBG:C_BADBG);
  wrap(score>=8?"Bravo, c'est solide ! Tu es pret.":(score>=5?"Pas mal ! Revois les fiches ou tu t'es trompe.":"Relis les fiches de cours puis recommence."),40,140,34,C_INK,C_BG);
  footer("OK : retour au menu");
  getkey();
}

/* ================= aide ================= */
static void aide(void){
  page("Mode d'emploi",H("#Se deplacer","Fleches haut/bas : choisir","OK ou EXE : ouvrir","BACK : revenir en arriere",
    "#Dans un calcul","Tape un nombre directement : il","remplace la valeur du champ en bleu.",
    "OK ou fleche bas : champ suivant","<x (effacer) : supprime un chiffre","(-) : met un signe moins",
    "x10^x : puissance de 10 (ex : 1450e6)",
    ">Fleche droite : EXPLICATION du calcul",
    "#Resultat","Le resultat s'affiche en vert, en","direct, avec le calcul detaille.",
    "Les valeurs de depart sont celles de","tes exercices : un exemple tout pret.",
    "#Cours et QCM","Les fiches resument tout le chapitre.","Le QCM tire 10 questions au hasard","et explique chaque reponse."),"BACK : retour");
}

int main(int argc,char *argv[]){
  static const char *const M[]={"Mouvement","Forces et Newton","Travail et energie","Puissance + exos","Cours (fiches)","QCM d'entrainement","Mode d'emploi"};
  static const char *const S[]={"vitesse, acceleration, eq. horaires","poids, PFD, plan incline, vecteurs","W, Ec, Ep, theoreme de l'energie cin.","P = W/dt, conversions, grue, dragster","10 fiches claires du chapitre 6 et 7","10 questions + correction expliquee","comment utiliser l'appli"};
  static const uint16_t CO[]={C_SEL,C_PURP,C_RES,C_ACC,C_TEAL,C_BAD,C_GREY};
  int s=0;
  for(;;){
    s=menu("Physique  Chap 6 et 7",M,S,CO,7,s,"OK : ouvrir   BACK : quitter");
    if(s<0)return 0;
    if(s==0)calcmenu("Mouvement",CINE,sizeof(CINE)/sizeof(CINE[0]));
    if(s==1)calcmenu("Forces et Newton",FORC,sizeof(FORC)/sizeof(FORC[0]));
    if(s==2)calcmenu("Travail et energie",ENER,sizeof(ENER)/sizeof(ENER[0]));
    if(s==3)calcmenu("Puissance + exos",PUIS,sizeof(PUIS)/sizeof(PUIS[0]));
    if(s==4)cours();
    if(s==5)qcm();
    if(s==6)aide();
  }
}
