// Angel and the Last Sense — démo (Nintendo 3DS) : prologue, forêt aux cloches, sanatorium, grand hôtel
// Jeu et univers : DidiKaria. Moteur repris de « Angel and the Stolen Voices ».
#include <3ds.h>
#include <citro3d.h>
#include <citro2d.h>
#include <tex3ds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <malloc.h>
#include <math.h>
#include <sys/stat.h>
#include "genere.h"
#include "maj.h"                                                   // lit d'abord les fichiers de la mise à jour installée
#ifndef VERSION
#define VERSION "?"
#endif

#define PI 3.14159265f
#define DTF (GX_TRANSFER_FLIP_VERT(0)|GX_TRANSFER_OUT_TILED(0)|GX_TRANSFER_RAW_COPY(0)|GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8)|GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8)|GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO))
static inline float clampf(float v,float a,float b){return v<a?a:v>b?b:v;}
static inline float lerp(float a,float b,float t){return a+(b-a)*t;}
static float angd(float a,float b){float d=fmodf(b-a+PI,2*PI);if(d<0)d+=2*PI;return d-PI;}
static float hasard(float a,float b){return a+(b-a)*(rand()/(float)RAND_MAX);}
#ifdef AUTOTEST
static FILE*jl;static void J(const char*f,...){va_list a;va_start(a,f);if(jl){vfprintf(jl,f,a);fputc('\n',jl);fflush(jl);}va_end(a);}
#else
#define J(...) ((void)0)
#endif

// ------------------------------------------------------------------ ressources
typedef struct{float p[3],t[2],n[3];u8 c[4];}Som;
typedef struct{char nom[16];u32 d,n;}Modele;
static Modele*mods;static u32 nmods;static Som*vbo;static C3D_Tex atlas;static C2D_Font police,titreF;static C2D_TextBuf tbuf;
static int M(const char*n){for(u32 i=0;i<nmods;i++)if(!strncmp(mods[i].nom,n,16))return i;J("modele absent %s",n);return 0;}
static void*lire(const char*nom,u32*t,bool lin){FILE*f=majOuvrir(nom);if(!f){J("absent %s",nom);if(t)*t=0;return NULL;}
	fseek(f,0,SEEK_END);u32 n=ftell(f);rewind(f);void*b=lin?linearAlloc(n):malloc(n+1);if(b){fread(b,1,n,f);if(!lin)((char*)b)[n]=0;}else J("memoire %s",nom);fclose(f);if(t)*t=b?n:0;return b;}

// Les décors tiennent à peine en mémoire tous ensemble : on garde les personnages, et on ne charge que la zone où l'on joue.
static const char*const FM[]={"m_personnages.bin","m_ciel.bin","m_maison.bin","m_entree.bin","m_foret.bin","m_chapelle.bin","m_sana.bin","m_sous.bin","m_hotel.bin"};enum{NFM=sizeof FM/sizeof*FM};
static const u8 FG[NFM]={0,0,1,1,1,1,2,2,3};static u32 fD[NFM],fN[NFM],fM[NFM];static int groupe_=-1;
static void chargeF(int i){FILE*f=majOuvrir(FM[i]);if(!f)return;fseek(f,8+fM[i]*sizeof(Modele),SEEK_SET);fread(vbo+fD[i],sizeof(Som),fN[i],f);fclose(f);GSPGPU_FlushDataCache(vbo+fD[i],fN[i]*sizeof(Som));}
static void charge(int g){if(g==groupe_)return;groupe_=g;u64 t=svcGetSystemTick();C3D_FrameSync();gspWaitForVBlank();gspWaitForVBlank();for(int i=0;i<NFM;i++)if(FG[i]==g)chargeF(i);J("zone %d chargee en %.0f ms",g,(svcGetSystemTick()-t)*1000./SYSCLOCK_ARM11);}
static void modInit(void){u32 h[NFM][2],m=0,b=0,mx_=0;for(int i=0;i<NFM;i++){FILE*f=majOuvrir(FM[i]);fread(h[i],4,2,f);fclose(f);nmods+=h[i][0];fM[i]=h[i][0];fN[i]=h[i][1];}
	for(int i=0;i<NFM;i++)if(!FG[i]){fD[i]=b;b+=fN[i];}for(int g=1;g<4;g++){u32 v=b;for(int i=0;i<NFM;i++)if(FG[i]==g){fD[i]=v;v+=fN[i];}if(v>mx_)mx_=v;}
	mods=malloc(nmods*sizeof(Modele));vbo=linearAlloc(mx_*sizeof(Som));for(int i=0;i<NFM;i++){FILE*f=majOuvrir(FM[i]);fseek(f,8,SEEK_SET);fread(mods+m,sizeof(Modele),fM[i],f);fclose(f);for(u32 k=0;k<fM[i];k++)mods[m+k].d+=fD[i];m+=fM[i];if(!FG[i])chargeF(i);}}

// ------------------------------------------------------------------ les lieux
enum{MAISON,ENTREE,FORET,CHAPELLE,HALL,DORT,SOUS,EXAM,RECEP,ETAGE};static int scene;
static float porteA,porteB,barr;static int ouverte;                 // barr : 0 arbres debout, 1 enfoncés ; ouverte : la cloche a sonné
static bool dansR(float x,float z,float a,float b,float c,float d){return x>a&&x<c&&z>b&&z<d;}
static float ecart(float x,float z){float b=1e9;for(int i=0;i<NCHEM;i++){const float*c=CHEM[i];if(c[5]>0&&!ouverte)continue;float dx=c[2]-c[0],dz=c[3]-c[1],l=dx*dx+dz*dz,u=l>0?clampf(((x-c[0])*dx+(z-c[1])*dz)/l,0,1):0;b=fminf(b,hypotf(x-c[0]-u*dx,z-c[1]-u*dz)-c[4]);}return b;}
static bool dansMaison(float x,float z,float m){for(int i=0;i<3;i++){float dx=x-MAIS[i][0],dz=z-MAIS[i][1],s=sinf(MAIS[i][2]),c=cosf(MAIS[i][2]),lx=dx*c-dz*s,lz=dx*s+dz*c;if(fabsf(lx)<1.75f+m&&fabsf(lz)<1.6f+m)return true;}return false;}
#define V1X 2.3f
#define V1Z 12.4f
#define V2X 6.2f
#define V2Z 29.4f
#define CLX 11.2f
#define CLZ 31.f
// le sanatorium. Le dortoir : onze places de chaque côté. P un malade, V un lit vide, . rien. Le lit LB n'était pas là autrefois : il vient de la place LC
static const char LITS[]="PVP.PPPVPVPPPVP.PVP.PP";enum{NLIT=22,LB=7,LC=3};
static const float FICH[5][2]={{-5.62f,3},{-5.62f,5.2f},{-5.62f,9.6f},{5.62f,2.8f},{5.62f,5}};
#define PL1 2.15f
#define PL2 8.8f
#define PLT (2*PL1+PL2)
static struct{bool jadis,cache,parle,mur;float jk,mt,ma,grace,u,grin,tete,teteB,ouvre,cam,sx,sz,resp;int nv,lit,act,force,silF;bool nuit,mort,main,regard,drape;float nuitK,bras,tourn,echo,echoA,cogne;}Sa;      // jadis : Blue touche un mur et voit autrefois ; cache : sous un lit ; u : chemin fait par le lit
// les sous-sols : des étagères, du verre par terre, trois tableaux noirs
static const float RAY[10][3]={{-6,-2.4f,3.6f},{-.8f,3.6f,3.6f},{-3.8f,1,6.8f},{2.6f,6,6.8f},{-6,-1.2f,10},{.6f,4,10},{-4.2f,2.2f,13.2f},{3.8f,6,13.2f},{-6,-3,16.4f},{-1.4f,6,16.4f}};
static const float TAB[3][3]={{-5.98f,5.2f,1},{5.98f,8.4f,-1},{-5.98f,11.6f,1}};
enum{NVER=9};static const float VER[NVER][3]={{-1.4f,5.1f,.85f},{3.4f,5.5f,.7f},{-1.9f,8.2f,.8f},{2.2f,8.6f,.75f},{.2f,11.4f,.9f},{-3.2f,11.9f,.6f},{-2.3f,14.8f,.85f},{1.6f,15,.7f},{-.4f,18.4f,.9f}};
static bool surVerre(float x,float z){for(int i=0;i<NVER;i++)if(hypotf(x-VER[i][0],z-VER[i][1])<VER[i][2])return true;return false;}
static bool rayon(float x,float z,float m){for(int i=0;i<10;i++)if(dansR(x,z,RAY[i][0]-m,RAY[i][2]-.24f-m,RAY[i][1]+m,RAY[i][2]+.24f+m))return true;return false;}
// le grand hôtel. Huit chambres : k pair à droite (x > 0), impair à gauche, tournées d'un demi-tour. lx : distance au couloir, lz : le long de la chambre
static const float CHZ[4]={5,12.5f,20,27.5f};
static struct{bool vise,vok,sait,mode;int act,k,arm,scn,num,vues,niv;bool fou,fige;float dans,ronde;float vx,vz,saut,flash,vu,perd,odeur,t,cam,asc,ascB,ouv,ferme;}Et;      // vise : Elior prépare un saut ; sait : il t'a vu entrer dans l'armoire ; scn : la scène de l'armoire
static int chNum,cible;                                            // la chambre où cinq tasses attendent, différente à chaque partie
static float chS(int k){return k&1?-1:1;}
static void chW(int k,float lx,float lz,float*x,float*z){float q=chS(k);*x=q*(1.5f+lx);*z=CHZ[k>>1]+q*lz;}
static int chL(float x,float z,float*lx,float*lz){int i=clampf(floorf((z-1.25f)/7.5f),0,3),k=i*2+(x<0);float q=chS(k);*lx=q*x-1.5f;*lz=q*(z-CHZ[i]);return k;}
static int chDe(float x,float z){float a,b;int k=chL(x,z,&a,&b);return a>0&&a<4.5f&&fabsf(b)<2.5f?k:-1;}
static bool libreEt(float x,float z){if(z<.5f||z>32.6f)return false;if(fabsf(x)<1.27f){for(int i=0;i<3;i++)if(hypotf(x-1.28f,z-8.4f-8*i)<.42f)return false;return true;}
	float a,b;int k=chL(x,z,&a,&b);if(a<.24f)return fabsf(b+1.5f)<.31f;
	return a<4.25f&&fabsf(b)<2.27f&&!dansR(a,b,2.18f,-1.10f,4.6f,.90f)&&!(a>1.68f&&a<3.52f&&b>1.62f)&&!(a>3.78f&&b>.66f&&b<1.5f)&&!(a<1.1f&&b<-1.88f)&&!(Et.niv==3&&k==cible&&a>3.2f&&b<-1.2f);}
static bool ligneEt(float x,float z,float X,float Z){int n=hypotf(X-x,Z-z)/.18f+1;for(int i=1;i<n;i++){float px=x+(X-x)*i/n,pz=z+(Z-z)*i/n,a,b;if(fabsf(px)<1.5f)continue;chL(px,pz,&a,&b);if(a<.12f?fabsf(b+1.5f)>.5f:a>4.5f||fabsf(b)>2.5f||(a>1.88f&&a<3.32f&&b>1.86f))return false;}return true;}      // les murs et les armoires cachent, pas les lits
static bool libreRe(float x,float z){static const float O[13][3]={{-2,3.5f,.5f},{-2,9.5f,.5f},{2,3.5f,.5f},{2,9.5f,.5f},{3.1f,4,.66f},{4.7f,6.4f,.66f},{3,6.3f,.66f},{3.9f,5.2f,.62f},{5.45f,8.8f,.6f},{-5.2f,1.2f,.45f},{-5.2f,11.8f,.45f},{5.2f,1.2f,.45f},{1.6f,11.8f,.45f}};
	if(fabsf(x)>5.6f||z<.5f||z>12.55f||dansR(x,z,-4.66f,4.65f,-3.24f,9.35f))return false;for(int i=0;i<13;i++)if(hypotf(x-O[i][0],z-O[i][1])<O[i][2])return false;return true;}
static float litX(int i){return i<11?-3.4f:3.4f;}static float litZ(int i){return 2.6f+2.2f*(i%11);}
static void litB(float*x,float*z){float u=Sa.u;if(u<PL1){*x=-3.4f+u;*z=litZ(LB);}else if(u<PL1+PL2){*x=-3.4f+PL1;*z=litZ(LB)-(u-PL1);}else{*x=-3.4f+PL1-(u-PL1-PL2);*z=litZ(LC);}}
static bool surLit(float x,float z,float m){float bx,bz;litB(&bx,&bz);if(fabsf(x-bx)<1+m&&fabsf(z-bz)<.475f+m)return true;int k=floorf((z-2.6f)/2.2f+.5f);if(k<0||k>10||fabsf(x)<2.4f-m||fabsf(z-litZ(k))>.475f+m)return false;k+=x>0?11:0;return LITS[k]!='.'&&k!=LB;}
static bool libre(float x,float z){
	if(scene==MAISON){if(z<5.5f)return z>.7f&&fabsf(x)<.72f;if(z<10.75f)return fabsf(x)<3.5f&&!dansR(x,z,-1.18f,7.65f,1.18f,9.25f);if(z<11.5f)return fabsf(x)<1.2f;
		return fabsf(x)<4.1f&&z<17.5f&&!dansR(x,z,-1.45f,12.7f,1.45f,16.25f)&&!(z>17.12f&&fabsf(x)<1.5f);}
	if(scene==ENTREE)return fabsf(x)<5&&z>.4f&&z<9;
	if(scene==HALL){if(fabsf(x)>5.62f||z<.5f||z>11.55f||dansR(x,z,1.25f,7.05f,5.35f,8.45f)||(z<.98f&&fabsf(x)>1.1f&&fabsf(x)<4.3f)||hypotf(x+2.6f,z-8.6f)<.6f)return false;for(int i=0;i<5;i++)if(fabsf(x-FICH[i][0])<.60f&&fabsf(z-FICH[i][1])<.68f)return false;return true;}
	if(scene==DORT)return fabsf(x)<4.25f&&z>.5f&&z<26.5f&&!surLit(x,z,.20f);
	if(scene==SOUS)return fabsf(x)<5.65f&&z>.5f&&z<19.6f&&!rayon(x,z,.22f);
	if(scene==EXAM)return fabsf(x)<2.5f&&z>.5f&&z<6.05f&&!dansR(x,z,.52f,2.72f,2.8f,4.08f)&&hypotf(x,z-3)>.5f&&hypotf(x+1.2f,z-4.6f)>.35f&&(Sa.drape||hypotf(x,z-.6f)>.62f);
	if(scene==RECEP)return libreRe(x,z);if(scene==ETAGE)return libreEt(x,z);
	if(scene==CHAPELLE){if(fabsf(x)>3.92f||z<.5f||z>17.2f||dansR(x,z,-1.28f,14.7f,1.28f,15.8f)||(z>17.2f&&fabsf(x)>1.f))return false;for(int i=0;i<5;i++){float b=4.f+i*2.1f;if(fabsf(x)>.83f&&fabsf(x)<3.42f&&z>b-.54f&&z<b+.5f)return false;}return true;}
	if(ecart(x,z)>-.28f||dansR(x,z,-.95f,-.5f,.95f,.5f)||hypotf(x+12.6f,z-26.4f)<1.1f||hypotf(x-V1X,z-V1Z)<.38f||hypotf(x-V2X,z-V2Z)<.38f||dansR(x,z,CLX-.55f,CLZ-1.45f,CLX+1,CLZ+1.45f)||dansMaison(x,z,.3f))return false;return z<49.2f;}
static bool libreCam(float x,float z){
	if(scene==MAISON)return z<5.4f?z>.5f&&fabsf(x)<.84f:z<10.85f?x>-3.65f&&x<3.75f:z<11.4f?fabsf(x)<1.35f:fabsf(x)<4.25f&&z<17.3f;
	if(scene==ENTREE)return fabsf(x)<5.6f&&z>.4f&&z<10;
	if(scene==HALL)return fabsf(x)<5.75f&&z>.30f&&z<11.7f;if(scene==DORT)return fabsf(x)<4.3f&&z>.30f&&z<26.7f;if(scene==SOUS)return fabsf(x)<5.75f&&z>.30f&&z<19.7f&&!rayon(x,z,.12f);if(scene==EXAM)return fabsf(x)<2.6f&&z>.30f&&z<6.2f;
	if(scene==RECEP)return fabsf(x)<5.75f&&z>.3f&&z<12.8f&&!dansR(x,z,-4.5f,4.8f,-3.4f,9.2f)&&hypotf(fabsf(x)-2,z-3.5f)>.38f&&hypotf(fabsf(x)-2,z-9.5f)>.38f;
	if(scene==ETAGE){if(z<.3f||z>32.8f)return false;if(fabsf(x)<1.36f)return true;float a,b;chL(x,z,&a,&b);return a<.14f?fabsf(b+1.5f)<.42f:a<4.36f&&fabsf(b)<2.36f&&!(a>1.76f&&a<3.44f&&b>1.76f);}
	if(scene==CHAPELLE)return fabsf(x)<3.65f&&z>.35f&&z<17.4f;
	return ecart(x,z)<.30f&&!dansMaison(x,z,.35f)&&!dansR(x,z,-.9f,-.4f,.9f,.4f);}
static float plafond(float z){return scene==MAISON?z<5.4f?2.5f:3.2f:scene==CHAPELLE?4.7f:scene==HALL?4:scene==DORT?3.7f:scene==SOUS?2.75f:scene==EXAM?3.05f:scene==RECEP?3.9f:scene==ETAGE?2.95f:9;}

// ------------------------------------------------------------------ son
static bool sonOK;static ndspWaveBuf wb[24];
enum{S_GRINCE,S_CLAQUE,S_TIC,S_TAC,S_PIERRE,S_BOIS,S_FOCUS,S_BIP,S_CLOCHE,S_COMPTINE,S_GOUPILLE,S_OUVRE,S_VAISSELLE,S_AMPOULE,S_COUPURE,S_PAS,S_CHOC,S_COEUR,S_GCLOCHE,S_CORDE,S_CRIS,S_PRISE,S_FEUILLES,S_DEPLACE,S_OEIL,S_FREDON,S_NOTE,S_SIFFLE,S_ROULE,S_VERRE,S_DING,S_SONNETTE,S_ASCENSEUR,S_SAUT,S_ARMOIRE,NS};
static const char*SN[NS]={"s_grince","s_claque","s_tic","s_tac","s_pierre","s_bois","s_focus","s_bip","s_cloche","s_comptine","s_goupille","s_ouvre","s_vaisselle","s_ampoule","s_coupure","s_pas","s_choc","s_coeur","s_gcloche","s_corde","s_cris","s_prise","s_feuilles","s_deplace","s_oeil","s_fredon","s_note","s_siffle","s_roule","s_verre","s_ding","s_sonnette","s_ascenseur","s_saut","s_armoire"};
static s16*sd[NS];static u32 sn[NS];enum{NBCL=4};static float volM[NBCL],volC[NBCL];static int canC=-1;static bool sourd;                 // sourd : Niko a perdu l'ouïe, le jeu n'a plus aucun son
static void volume(int c,float g,float d){float m[12]={0};m[0]=g;m[1]=d;ndspChnSetMix(c,m);}
static void sonInit(void){if(R_FAILED(ndspInit()))return;sonOK=true;ndspSetOutputMode(NDSP_OUTPUT_STEREO);
	const char*mu[NBCL]={"foret.raw","maison.raw","murmure.raw","valse.raw"};
	for(int i=0;i<NBCL;i++){u32 t;void*b=lire(mu[i],&t,true);if(!b)continue;ndspChnReset(i);ndspChnSetInterp(i,NDSP_INTERP_LINEAR);ndspChnSetRate(i,22050);ndspChnSetFormat(i,NDSP_FORMAT_STEREO_PCM16);volume(i,0,0);
		wb[i].data_vaddr=b;wb[i].nsamples=t/4;wb[i].looping=true;DSP_FlushDataCache(b,t);ndspChnWaveBufAdd(i,&wb[i]);}
	for(int i=0;i<NS;i++){char n[24];snprintf(n,24,"%s.raw",SN[i]);sd[i]=lire(n,&sn[i],true);if(sd[i])DSP_FlushDataCache(sd[i],sn[i]);}}
static int sonP(int s,float g,float d){static int c;if(!sonOK||!sd[s]||(sourd&&s!=S_SIFFLE))return -1;int k=NBCL+c;c=(c+1)%10;if(k==canC&&s!=S_COMPTINE){k=NBCL+c;c=(c+1)%10;}
	ndspChnWaveBufClear(k);ndspChnReset(k);ndspChnSetInterp(k,NDSP_INTERP_LINEAR);ndspChnSetRate(k,22050*(s==S_PIERRE||s==S_BOIS?hasard(.9f,1.1f):1));ndspChnSetFormat(k,NDSP_FORMAT_MONO_PCM16);volume(k,g,d);
	memset(&wb[k],0,sizeof wb[k]);wb[k].data_vaddr=sd[s];wb[k].nsamples=sn[s]/2;ndspChnWaveBufAdd(k,&wb[k]);return k;}
static void son(int s,float v){sonP(s,v,v);}
static void coupeSon(void){sourd=true;volM[0]=volM[1]=volM[2]=volM[3]=0;if(sonOK){for(int i=0;i<NBCL;i++)volume(i,0,0);for(int i=NBCL;i<NBCL+10;i++)ndspChnWaveBufClear(i);}son(S_SIFFLE,.55f);}      // il reste un sifflement, puis rien
static void sonT(int s,float v,float t){int k=sonP(s,v,v);if(k>=0)ndspChnSetRate(k,22050*t);}      // t : hauteur

// ------------------------------------------------------------------ micro : on mesure le bruit de la pièce, il n'y a pas d'option pour le couper
static u8*micBuf;static bool micOK;static float micNiv,micSeuil;
static void micDebut(void){if(micBuf)return;micNiv=0;micBuf=memalign(0x1000,0x10000);if(!micBuf)return;memset(micBuf,0,0x10000);if(R_FAILED(micInit(micBuf,0x10000)))return;
	micOK=R_SUCCEEDED(MICU_StartSampling(MICU_ENCODING_PCM16_SIGNED,MICU_SAMPLE_RATE_8180,0,micGetSampleDataSize(),true));J("micro %d",micOK);}
static void micFin(void){if(micOK)MICU_StopSampling();if(micBuf){micExit();free(micBuf);micBuf=NULL;}micOK=false;}
static void micLit(void){if(!micOK)return;u32 t=micGetSampleDataSize(),p=micGetLastSampleOffset()&~1u;float s=0,m=0;for(int i=0;i<256;i++){s16 v=*(s16*)(micBuf+(p+t-512+i*2)%t);m+=v;s+=(float)v*v;}m/=256;micNiv=lerp(micNiv,sqrtf(fmaxf(0,s/256-m*m))/32768,.3f);}

// ------------------------------------------------------------------ rendu 3D
static DVLB_s*dvlb;static shaderProgram_s prog;static int uVp,uMdl,uLdir,uAmb,uDif,uLpos,uLcol,uTei,uPlus,uFog;
static C3D_RenderTarget*tG,*tD,*tB;static C3D_Mtx VP;static Som*dyn[2];static int dynN,dynB;static bool mir;   // mir : on dessine le reflet
#define DYNMAX 2400
static float mirZ;      // le plan du miroir
static u32 brume=0xFF24170E;      // sombre dans la cave                                       // ABGR
static void cullN(void){C3D_CullFace(mir?GPU_CULL_FRONT_CCW:GPU_CULL_BACK_CCW);}
static void etat3D(void){C3D_BindProgram(&prog);
	C3D_AttrInfo*a=C3D_GetAttrInfo();AttrInfo_Init(a);AttrInfo_AddLoader(a,0,GPU_FLOAT,3);AttrInfo_AddLoader(a,1,GPU_FLOAT,2);AttrInfo_AddLoader(a,2,GPU_FLOAT,3);AttrInfo_AddLoader(a,3,GPU_UNSIGNED_BYTE,4);
	C3D_BufInfo*b=C3D_GetBufInfo();BufInfo_Init(b);BufInfo_Add(b,vbo,sizeof(Som),4,0x3210);C3D_TexBind(0,&atlas);
	for(int i=0;i<6;i++)C3D_TexEnvInit(C3D_GetTexEnv(i));
	C3D_TexEnv*e=C3D_GetTexEnv(0);C3D_TexEnvSrc(e,C3D_RGB,GPU_TEXTURE0,GPU_PRIMARY_COLOR,0);C3D_TexEnvFunc(e,C3D_RGB,GPU_MODULATE);C3D_TexEnvSrc(e,C3D_Alpha,GPU_TEXTURE0,GPU_PRIMARY_COLOR,0);C3D_TexEnvFunc(e,C3D_Alpha,GPU_REPLACE);
	e=C3D_GetTexEnv(1);C3D_TexEnvSrc(e,C3D_RGB,GPU_CONSTANT,GPU_PREVIOUS,GPU_PRIMARY_COLOR);C3D_TexEnvOpRgb(e,GPU_TEVOP_RGB_SRC_COLOR,GPU_TEVOP_RGB_SRC_COLOR,GPU_TEVOP_RGB_SRC_ALPHA);C3D_TexEnvFunc(e,C3D_RGB,GPU_INTERPOLATE);
	C3D_TexEnvSrc(e,C3D_Alpha,GPU_PREVIOUS,0,0);C3D_TexEnvFunc(e,C3D_Alpha,GPU_REPLACE);C3D_TexEnvColor(e,brume);
	C3D_DepthTest(true,GPU_GREATER,GPU_WRITE_ALL);cullN();C3D_AlphaTest(true,GPU_GREATER,100);C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_ONE,GPU_ZERO,GPU_ONE,GPU_ZERO);}
static void etatAlpha(bool add){C3D_TexEnv*e=C3D_GetTexEnv(0);C3D_TexEnvFunc(e,C3D_Alpha,GPU_MODULATE);C3D_TexEnvInit(C3D_GetTexEnv(1));C3D_FVUnifSet(GPU_VERTEX_SHADER,uFog,0,0,0,1);
	C3D_DepthTest(true,GPU_GREATER,GPU_WRITE_COLOR);C3D_AlphaTest(true,GPU_GREATER,3);C3D_CullFace(GPU_CULL_NONE);C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_SRC_ALPHA,add?GPU_ONE:GPU_ONE_MINUS_SRC_ALPHA,GPU_ONE,GPU_ONE);}
static void teinte(float r,float g,float b,float ar,float ag,float ab){C3D_FVUnifSet(GPU_VERTEX_SHADER,uTei,r,g,b,1);C3D_FVUnifSet(GPU_VERTEX_SHADER,uPlus,ar,ag,ab,0);}
static void lum(float a,float b,float c,float d){C3D_FVUnifSet(GPU_VERTEX_SHADER,uAmb,a,b,c,0);C3D_FVUnifSet(GPU_VERTEX_SHADER,uDif,d,d,d*1.05f,0);}
static C3D_Mtx at(float x,float y,float z,float ry,float s){C3D_Mtx m;Mtx_Identity(&m);if(mir){Mtx_Translate(&m,0,0,2*mirZ,true);Mtx_Scale(&m,1,1,-1);}Mtx_Translate(&m,x,y,z,true);Mtx_RotateY(&m,ry,true);Mtx_Scale(&m,s,s,s);return m;}
static int nTri;static void dess(int m,const C3D_Mtx*x){nTri+=mods[m].n/3;C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,uMdl,x);C3D_DrawArrays(GPU_TRIANGLES,mods[m].d,mods[m].n);}
static C3D_Mtx fils(const C3D_Mtx*p,float x,float y,float z,float rx,float ry,float rz){C3D_Mtx m=*p;Mtx_Translate(&m,x,y,z,true);if(ry)Mtx_RotateY(&m,ry,true);if(rx)Mtx_RotateX(&m,rx,true);if(rz)Mtx_RotateZ(&m,rz,true);return m;}

// ------------------------------------------------------------------ personnages
enum{NIKO,BLUE,ELIOR,ANGEL,CINQ,VIDE,NA};
static char nomC[28]="Personne";                                   // le prénom de la Cinquième, écrit par le joueur
static const char*NOM[NA]={"Niko","Blue","Elior","Angel",nomC,"..."},*CLE[NA]={"niko","blue","elior","angel","cinq","vide"},*PRE[NA]={"k","b","e","f","c","i"};
static const float TAILLE[NA]={.944f,.923f,.964f,.84f,.83f,1.13f},EP[NA]={.245f,.235f,.25f,.205f,.198f,.212f};      // 1,84 m, 1,80 m, 1,88 m, 1,64 m, 1,62 m, plus de 2 m
typedef struct{float bas,tx,ty,hx,hy,hz,ap[2],ar[2],ae[2],lp[2],lk[2];}Pose;   // [0] gauche, [1] droite
typedef struct{int torse,tete[4],bras,avant,avantG,cuisse,tibia,pan,cote;}Corps;
static Corps co[NA];static int H=ANGEL;                             // H : qui on joue
typedef struct{bool la;float x,z,a,vx,vz,ph,parle,clin,hoche,voile,va,peur;int n,face,cible;float dx[4],dz[4];bool tourne,assis;int tend;float ta;Pose p;}Acteur;
static Acteur ac[NA];static int porte;static float temps,oeilK,secousse;static bool oeil,lampeN,oreilles;/* porte : 1 assiettes ; lampeN : Niko tient la lampe */
static int lampeQ=NIKO;            // qui tient la lampe
static int mSous[2],mExam[2],mAssis;
static int mChf[3],mRecep,mEtage[4],mChambre,mArm,mArP[2],mChariot,mCleA,mCabine,mAsP;
static int mHall[2],mDort[2],mLitM[2],mCorps[2],mTeteM,mChaise;
static int mCuisine,mAss,mPile,mVerre,mCouv,mBout,mLampe,mRepas,mTarte,mCles,mMontre,mTorchon,mBatt,mBal,mCiel,mDedans,mDrap,mLis,mFo,mBarr,mChap,mPort,mCloche,mMart,mPorteS,mVeil,mFlam,mNef,mVit,mClo;
static Corps corps(int q){char b[20];Corps c;const char*p=PRE[q];
#define X(f,n) snprintf(b,20,"%s_" n,p);c.f=M(b)
	X(torse,"torse");X(tete[0],"tete");X(tete[1],"tetef");X(tete[2],"tetes");c.tete[3]=c.tete[2];X(bras,"bras");X(avant,"avant");X(cuisse,"cuisse");X(tibia,"tibia");X(pan,"pan");
#undef X
	c.avantG=c.avant;c.cote=q==ANGEL?M("f_cote"):-1;if(q==NIKO){c.avantG=M("k_avantg");c.tete[3]=M("k_tetej");}return c;}
static void mele(Pose*a,const Pose*b,float k){float*x=(float*)a;const float*y=(const float*)b;for(u32 i=0;i<sizeof(Pose)/4;i++)x[i]+=(y[i]-x[i])*k;}
static float hTete(int i){return 1.76f*TAILLE[i]-(ac[i].assis?.40f*TAILLE[i]:0);}
static void dessPerso(int q,const C3D_Mtx*base,const Pose*p,float voile,int face){
	const Corps*c=&co[q];float ep=EP[q];C3D_Mtx h=fils(base,0,.92f+p->bas,0,0,0,0),t=fils(&h,0,0,0,p->tx,p->ty,0),m;
	dess(c->torse,&t);if(q==ELIOR&&scene==MAISON)dess(mTorchon,&t);m=fils(&t,0,q==VIDE?.60f:.58f,0,p->hx,p->hy,p->hz);dess(c->tete[face],&m);
	float lm=fmaxf(p->lp[0],p->lp[1]),ln=fminf(p->lp[0],p->lp[1]);
	if(c->cote>=0){bool as=ac[q].assis;m=fils(&h,0,0,-.075f,(as?.25f:fmaxf(.05f,-ln*.75f))+voile,p->ty*.5f,0);if(as)Mtx_Scale(&m,1,.62f,1);dess(c->pan,&m);if(!as)for(int i=0;i<2;i++){m=fils(&h,i?-.118f:.118f,-.01f,.05f,-fmaxf(0,p->lp[i])*.75f+voile*.6f,p->ty*.5f,i?-.09f:.09f);dess(c->cote,&m);}}
	else{bool as=ac[q].assis;m=fils(&h,0,0,0,as?-.35f:(-(lm+ln)*.5f)+voile*.5f,0,0);Mtx_Scale(&m,1,as?.5f:1,1+.55f*(as?.6f:fmaxf(lm,-ln)));dess(c->pan,&m);}
	if(q==NIKO){m=fils(&h,-.215f,-.05f,.10f,-lm*.3f+voile,0,.05f*sinf(ac[q].ph));dess(mCles,&m);}
	for(int i=0;i<2;i++){float s=i?-1:1;m=fils(&h,s*(q==ANGEL||q==CINQ?.080f:.095f),0,0,-p->lp[i],0,0);dess(c->cuisse,&m);m=fils(&m,0,-.44f,0,p->lk[i],0,0);dess(c->tibia,&m);
		m=fils(&t,s*ep,q==VIDE?.50f:.49f,0,-p->ap[i],0,s*p->ar[i]);dess(c->bras,&m);m=fils(&m,0,-.28f,0,-p->ae[i],0,0);dess(i?c->avant:c->avantG,&m);if(q==ELIOR&&!i)dess(mMontre,&m);
		if(q==lampeQ&&i&&lampeN){C3D_Mtx o=fils(&m,0,-.33f,.03f,0,0,0);o=at(o.r[0].w,o.r[1].w-.31f,o.r[2].w,ac[q].a,1);teinte(1.5f,1.5f,1.5f,.25f,.20f,.10f);dess(mLampe,&o);teinte(1,1,1,0,0,0);}
		if(q==NIKO&&!i&&porte==5){C3D_Mtx o=fils(&m,0,-.30f,.03f,0,0,0);o=at(o.r[0].w,o.r[1].w+.12f,o.r[2].w,ac[q].a,.8f);dess(mMart,&o);}}
	if(q==ANGEL&&porte==1){float a=ac[q].a,X=ac[q].x+sinf(a)*.36f,Z=ac[q].z+cosf(a)*.36f;m=at(X,.82f+p->bas,Z,a,1);dess(mPile,&m);}}
static void vers(int i,float x,float z){Acteur*a=&ac[i];if(a->n<4){a->dx[a->n]=x;a->dz[a->n]=z;a->n++;}}
static struct{float x,y,z,lx,ly,lz;}cam;static float camA,camP=.16f,camD=3.6f;
static int sonDe(int s,float x,float z,float v){                    // un son placé : volume et côté selon la caméra
	float a=atan2f(cam.lx-cam.x,cam.lz-cam.z),dx=x-ac[H].x,dz=z-ac[H].z,d=hypotf(dx,dz),g=v/(1+d*d*.022f),p=d>.3f?(-dx*cosf(a)+dz*sinf(a))/d:0;return sonP(s,g*(.62f-.42f*p),g*(.62f+.42f*p));}
static float dVide(void);
static void majActeur(int i,float dt){
	static const float MY[NA]={.06f,.05f,.05f,.05f,.03f,0};Acteur*a=&ac[i];if(!a->la)return;Pose c={0};
	if(a->n){float dx=a->dx[0]-a->x,dz=a->dz[0]-a->z,d=hypotf(dx,dz),v=i==VIDE?1.1f:i==ANGEL?1.5f:1.75f;if(d<.06f){a->n--;for(int k=0;k<a->n;k++){a->dx[k]=a->dx[k+1];a->dz[k]=a->dz[k+1];}a->vx=a->vz=0;}
		else{a->vx=dx/d*v;a->vz=dz/d*v;float m=fminf(1,d/(v*dt));a->x+=a->vx*dt*m;a->z+=a->vz*dt*m;}a->tourne=false;}
	float v=hypotf(a->vx,a->vz),but=a->a;if(v>.1f)but=atan2f(a->vx,a->vz);else if(a->tourne)but=a->ta;else if(a->cible>=0)but=atan2f(ac[a->cible].x-a->x,ac[a->cible].z-a->z);
	float e=angd(a->a,but);if(!a->assis&&(v>.1f||a->tourne||fabsf(e)>.25f))a->a+=i==VIDE?clampf(e,-dt*2.6f,dt*2.6f):e*fminf(1,dt*(v>.1f?9:5));
	if(i==VIDE){                                                    // raide : les bras pendent, la tête penche
		c.ar[0]=c.ar[1]=.05f;c.hz=.20f+.02f*sinf(temps*.9f);c.tx=.05f;c.ae[0]=c.ae[1]=.05f;
		if(a->assis){c.bas=-.36f;c.lp[0]=c.lp[1]=1.42f;c.lk[0]=c.lk[1]=1.38f;c.tx=.10f;c.ap[0]=c.ap[1]=.50f;c.ae[0]=c.ae[1]=.70f;}
		if(a->tend){c.ap[1]=1.44f;c.ae[1]=.10f;c.ar[1]=.02f;c.hz=.42f;c.tx=.10f;}
		if(v>.15f){float ph=a->ph;a->ph+=dt*4.1f*fmaxf(1,v*.72f);if((int)(ph/PI)!=(int)(a->ph/PI)){sonDe(S_PAS,a->x,a->z,Sa.nuit?1.35f:.95f);if(Sa.nuit){Sa.echo=clampf(1.25f-dVide()/9,0,1);Sa.echoA=camA-atan2f(a->x-ac[H].x,a->z-ac[H].z);}float d=hypotf(a->x-ac[H].x,a->z-ac[H].z);if(sourd&&d<8)secousse=1-d/8;}      // ses pas se sentent dans le sol
			float s=sinf(a->ph),q=cosf(a->ph);s=clampf(s*1.7f,-1,1);c.lp[0]=s*.34f;c.lp[1]=-c.lp[0];c.lk[0]=.35f*fmaxf(0,q);c.lk[1]=.35f*fmaxf(0,-q);c.ap[0]=-s*.07f;c.ap[1]=s*.07f;c.ty=.05f*s;}
		mele(&a->p,&c,fminf(1,dt*14));return;}
	if(v>.15f){float ph=a->ph;a->ph+=dt*(3.1f+v*1.9f)*(TAILLE[i]<.9f?1.1f:1);if((int)(ph/PI)!=(int)(a->ph/PI)){float d=hypotf(a->x-ac[H].x,a->z-ac[H].z),g=(i!=H?.30f:.50f)/(1+d*.25f);sonP(scene>=FORET?S_PIERRE:S_BOIS,g,g);}
		float k=clampf(v/3.6f,0,1),s=sinf(a->ph),q=cosf(a->ph);c.bas=-.02f-.04f*k*fabsf(q);c.tx=.03f+.12f*k;c.ty=.07f*s;c.hx=-.05f*k;c.lp[0]=s*(.38f+.4f*k);c.lp[1]=-c.lp[0];c.lk[0]=.12f+(.35f+.8f*k)*fmaxf(0,q);c.lk[1]=.12f+(.35f+.8f*k)*fmaxf(0,-q);
		c.ap[0]=-s*(.28f+.35f*k);c.ap[1]=-c.ap[0];c.ae[0]=c.ae[1]=.28f+.5f*k;c.ar[0]=c.ar[1]=.13f;}
	else{float s=sinf(a->va+=dt*1.5f);c.bas=-.012f+.006f*s;c.lp[0]=.04f;c.lp[1]=-.03f;c.lk[0]=c.lk[1]=.04f;c.ar[0]=c.ar[1]=i==NIKO?.17f:.13f;c.ae[0]=c.ae[1]=.22f+.03f*s;c.tx=.012f*s;
		if(i==NIKO&&!(lampeN&&lampeQ==NIKO)&&scene!=DORT){c.ap[0]=c.ap[1]=.50f;c.ae[0]=c.ae[1]=1.42f+.03f*s;c.ar[0]=c.ar[1]=-.30f;c.hz=.05f*sinf(a->va*.45f);}
		if(i==BLUE){c.ap[0]=c.ap[1]=.25f;c.ae[0]=c.ae[1]=.75f;c.ar[0]=c.ar[1]=-.12f;}
		if(i==ANGEL){c.ap[0]=c.ap[1]=.30f;c.ae[0]=c.ae[1]=1.30f;c.ar[0]=c.ar[1]=-.16f;}      // les bras croisés dans son manteau
		if(i==CINQ){c.ar[0]=c.ar[1]=.07f;c.ae[0]=c.ae[1]=.10f;c.hx=.08f;}}
	if(i==ANGEL&&porte==1){c.ap[0]=c.ap[1]=.55f;c.ae[0]=c.ae[1]=1.0f;c.ar[0]=c.ar[1]=-.10f;}
	if(i==lampeQ&&lampeN){c.ap[1]=.85f;c.ae[1]=.70f;c.ar[1]=.05f;c.ap[0]*=.6f;c.ae[0]=fmaxf(c.ae[0],.4f);}
	if(a->tend==2){float s=sinf(temps*7+i*1.3f);c.ap[1]=2.75f;c.ae[1]=.35f+.25f*s;c.ar[1]=.25f+.30f*s;c.ap[0]=i&1?2.6f:.2f;c.ar[0]=.25f-.25f*s;}      // de grands signes
	else if(a->tend){c.ap[0]=c.ap[1]=1.45f;c.ae[0]=c.ae[1]=.15f;c.ar[0]=c.ar[1]=-.05f;c.tx=.22f;}
	if(a->assis){c.bas=-.40f+.004f*sinf(a->va);c.lp[0]=c.lp[1]=1.42f;c.lk[0]=c.lk[1]=1.38f;c.tx=.05f;c.ap[0]=c.ap[1]=.52f;c.ae[0]=c.ae[1]=.98f;c.ar[0]=c.ar[1]=-.05f;}
	if(a->cible>=0&&ac[a->cible].la&&v<.2f)c.hy=clampf(angd(a->a,atan2f(ac[a->cible].x-a->x,ac[a->cible].z-a->z)),-.9f,.9f);
	if(a->parle>0){a->parle-=dt;c.hx+=.05f*sinf(temps*7);c.hz=.03f*sinf(temps*3.1f);if(i==NIKO&&!lampeN&&a->peur<=0)c.ae[1]+=.35f+.2f*sinf(temps*4);}
	if(a->peur>0){a->peur-=dt;float k=clampf(a->peur*2,0,1);c.bas-=.055f*k;c.tx+=.16f*k;c.hx-=.10f*k;c.hy+=.03f*sinf(temps*47)*k;for(int j=0;j<(lampeN&&i==lampeQ?1:2);j++){c.ap[j]=lerp(c.ap[j],.95f,k);c.ae[j]=lerp(c.ae[j],1.75f,k);c.ar[j]=lerp(c.ar[j],-.28f,k);}}
	if(a->hoche>0){a->hoche-=dt;c.hx+=.24f*fabsf(sinf(a->hoche*4.2f));}
	mele(&a->p,&c,fminf(1,dt*9));a->clin-=dt;if(a->clin<-.13f)a->clin=hasard(1.8f,4.6f);a->voile=MY[i]*sinf(temps*1.7f+i)*(scene==FORET?.7f:.25f);}

// ------------------------------------------------------------------ état du jeu
enum{MENU,MICRO,NOMME,NOIR,JEU,PASSE,CROCHET,TIRE,PRIS,SILENCE,TITRE,FIN,PAUSE,CARILLON,POUSSE,CODEG,LETTRES,MAIN,ZONES};static int etat=MENU;static float tEtat;
static bool souvOu(int i,float*x,float*z);
typedef struct{float x,z,cam,camy;bool ok,court,pause,oeil;}Entree;static Entree E;static void zone3(void);
enum{E_TABLE,E_APRES,E_COULOIR,F_DEP,F_BATTANT,F_SERRURE,F_PORTE,F_CHAPELLE,E_FINI,C_NEF,C_CARILLON,C_CORDE,V_FUITE,E_FIN1,S_HALL,S_CLE,S_NIKO,S_LITS,E_FIN2,S_SOUS,S_EXAM,S_AVEUGLE,E_FIN3,H_REC,H_ETAGE,H_CLE,E_FIN4,H_ET1,H_ET2};static int etape;      // la 0.1 s'arrêtait à E_FINI, la 0.2 à E_FIN1, la 0.3 à E_FIN2, la 0.4 à E_FIN3
static int vus,sonne,nAss,huile[2]={2,2},prises;static bool noir,suit;static float lumi=1,lumiB=1,ecoute,ecouteB,onde[4],gres,tJeu,toast,noirF,tuto,tCoeur,bruitT;static int ondeN,inter;static float cordeL,clarte,clarteB;static bool entendu,yeux;static int vus2;      // entendu : le joueur a fait du bruit devant lui
static float vue[6];static char plan[16]="auto";static int parleur=ANGEL;
static struct{float x,z;int etape;}rep_;                            // où l'on reprend quand il nous touche
// Dix-huit choses de la maison, égarées là où elles n'ont rien à faire. scene, x, z ; à l'hôtel : étage, puis x et z dans la chambre
enum{NSOUV=18};static int souv,zmax_,souvP=-1;static const char*const SNOM[NSOUV]={"La fourchette","Le couteau","La petite cuillère","Le verre","La serviette","L'assiette","Le gant","L'écharpe","Le peigne","Les lunettes","Le bouton","Le petit miroir","La photo","La liste","Le réveil","Le carnet","Le double de clés","Le rond de bois"};
static const struct{s8 sc,k;float x,z;}SP[NSOUV]={{FORET,0,9.4f,23},{FORET,0,-2,38.8f},{FORET,0,-15.8f,25},{FORET,0,8.6f,35.2f},{FORET,0,-2.7f,14.8f},{CHAPELLE,0,3.5f,13.6f},{HALL,0,4.9f,10.8f},{DORT,0,3.9f,14.7f},{DORT,0,-3.9f,23.5f},{SOUS,0,5.2f,1.5f},{SOUS,0,-5.2f,18.5f},{EXAM,0,-2.1f,5.7f},{RECEP,0,-5.1f,9.2f},{RECEP,0,5.1f,12.1f},{ETAGE,10+6,1.f,1.6f},{ETAGE,20+1,1.f,1.8f},{ETAGE,30+7,1.f,1.6f},{ETAGE,30+0,1.f,1.6f}};
static int zoneDe(int e){return e>=H_REC||e==E_FIN3?3:e>=S_HALL||e==E_FIN1?2:e>=F_DEP?1:0;}
static int nSouv(int a,int b){int n=0;for(int i=a;i<b;i++)n+=souv>>i&1;return n;}
typedef struct{char m[4];int ver,scene,etape,vus,sonne,huile[2],prises,fini;float t,seuil,x,z;char nom[28];}Sauv;static Sauv sv;static bool svOK;
#define DOS "sdmc:/3ds/AngelLastSense"
#define SAUV DOS "/partie.sav"
#define TMP DOS "/partie.tmp"
// La carte SD peut mettre près d'une seconde à répondre : un second fil écrit pendant que le jeu continue. On écrit à côté, puis on remplace, pour ne jamais perdre l'ancienne partie.
#ifdef AUTOTEST
static int mesN;static float mesM;
#endif
static Sauv svE;static Thread svT;static LightEvent svDit,svFait;static LightLock svL;static volatile bool svFin,svAtt,svRes,svNeuf;
static void photoEcrit(void);static volatile bool svPhoto;
static bool ecritSauv(const Sauv*q){
#ifdef LENT
	svcSleepThread(900000000LL);
#endif
	FILE*f=fopen(TMP,"wb");bool ok=f&&fwrite(q,sizeof*q,1,f)==1;if(f)ok=!fclose(f)&&ok;if(ok){remove(SAUV);ok=!rename(TMP,SAUV);}return ok;}
static void filSauv(void*a){(void)a;for(;;){LightEvent_Wait(&svDit);for(;;){LightLock_Lock(&svL);bool b=svAtt;Sauv q=svE;svAtt=false;bool ph=svPhoto;svPhoto=false;if(ph){LightLock_Unlock(&svL);photoEcrit();LightLock_Lock(&svL);}if(!b)LightEvent_Signal(&svFait);LightLock_Unlock(&svL);if(!b)break;bool ok=ecritSauv(&q);svRes=ok;svNeuf=true;}if(svFin)return;}}
static void sauvInit(void){mkdir("sdmc:/3ds",0777);mkdir(DOS,0777);LightLock_Init(&svL);LightEvent_Init(&svDit,RESET_ONESHOT);LightEvent_Init(&svFait,RESET_STICKY);LightEvent_Signal(&svFait);s32 p=0x30;svcGetThreadPriority(&p,CUR_THREAD_HANDLE);
#ifndef SYNC
	svT=threadCreate(filSauv,NULL,16*1024,p+1,-2,false);
#endif
	if(!svT)J("PAS DE FIL pour la sauvegarde");}
static void sauvAttend(void){if(svT)LightEvent_Wait(&svFait);}      // avant de relire la partie, ou de quitter
static void sauvMaj(void){if(svNeuf){svNeuf=false;svOK=svRes;toast=svRes?2.6f:-2.6f;J("sauvegarde %d etape %d",svRes,sv.etape);}}
static void sauvFerme(void){if(!svT)return;sauvAttend();svFin=true;LightEvent_Signal(&svDit);threadJoin(svT,U64_MAX);threadFree(svT);svT=NULL;}
static void litSauv(void){sauvAttend();sauvMaj();svOK=false;for(int k=0;k<2&&!svOK;k++){FILE*f=fopen(k?TMP:SAUV,"rb");if(!f)continue;memset(&sv,0,sizeof sv);int n=fread(&sv,1,sizeof sv,f);fclose(f);svOK=n==(int)sizeof sv&&!memcmp(sv.m,"ALS1",4)&&sv.ver==n;}sv.nom[27]=0;}
static void photoSauve(void);
static void ecritFond(void){if(!svT){svRes=ecritSauv(&sv);svNeuf=true;return;}
	LightLock_Lock(&svL);svE=sv;svAtt=true;LightEvent_Clear(&svFait);LightLock_Unlock(&svL);LightEvent_Signal(&svDit);}
static void sauve(bool fini){memset(&sv,0,sizeof sv);memcpy(sv.m,"ALS1",4);sv.ver=sizeof sv;sv.scene=scene;sv.etape=etape;sv.vus=vus;sv.sonne=sonne|vus2<<8;if(zoneDe(etape)>zmax_)zmax_=zoneDe(etape);sv.huile[0]=huile[0]|souv<<8;sv.huile[1]=huile[1]|zmax_<<8;sv.prises=prises;sv.fini=fini;sv.t=tJeu;sv.seuil=micSeuil;sv.x=ac[H].x;sv.z=ac[H].z;strcpy(sv.nom,nomC);
#ifdef AUTOTEST
	mesN=60;mesM=0;
#endif
	svOK=true;ecritFond();}
static void va(int e){etat=e;tEtat=0;}
static void met(int i,float x,float z,float a){Acteur*q=&ac[i];memset(q,0,sizeof*q);q->la=true;q->x=x;q->z=z;q->a=a;q->cible=-1;q->clin=2+i*.7f;}

// ------------------------------------------------------------------ dialogues et mise en scène (romfs/textes.txt)
static char*textes;static float seuilM(void);
static struct{const char*p;char t[256];int qui,n;float a,pause,mic;bool micB;bool on,att,plein;void(*fin)(void);}D;
static int acteur(const char*n){for(int i=0;i<NA;i++)if(!strcasecmp(n,CLE[i]))return i;return -1;}
static void ordre(const char*l,int n){char b[80],c[16]="",a[24]="",e[24]="";float x=0,z=0;if(n>79)n=79;memcpy(b,l,n);b[n]=0;sscanf(b,"%15s %23s %23s",c,a,e);int i=acteur(a),nb=sscanf(b,"%*s %*s %f %f",&x,&z);
	if(!strcmp(c,"cam"))snprintf(plan,16,"%.15s",a);
	else if(!strcmp(c,"attends"))D.att=true;
	else if(!strcmp(c,"porte")){bool o=a[0]=='1';son(S_GRINCE,o?.85f:.45f);porteB=o?1.75f:0;}
	else if(!strcmp(c,"son")){char k[24];snprintf(k,24,"s_%s",a);for(int j=0;j<NS;j++)if(!strcmp(k,SN[j])){if(j==S_CHOC&&scene==MAISON)sonP(j,.75f,.35f);else son(j,j==S_BOIS?.5f:.85f);}if(ecouteB>0){onde[ondeN]=1;ondeN=(ondeN+1)%4;}}
	else if(!strcmp(c,"vue")){snprintf(plan,16,"vue");sscanf(b,"%*s %f %f %f %f %f %f",&vue[0],&vue[1],&vue[2],&vue[3],&vue[4],&vue[5]);}
	else if(!strcmp(c,"noir"))noir=a[0]=='1';
	else if(!strcmp(c,"lumiere"))lumiB=atof(a);
	else if(!strcmp(c,"barriere"))barr=.001f;
	else if(!strcmp(c,"gresille"))gres=atof(a);
	else if(!strcmp(c,"ecoute"))ecouteB=a[0]=='1';
	else if(!strcmp(c,"sourd"))coupeSon();
	else if(!strcmp(c,"oreilles"))oreilles=true;
	else if(!strcmp(c,"clarte"))clarteB=atof(a);
	else if(!strcmp(c,"corde")){cordeL=.001f;}
	else if(!strcmp(c,"micro")){micDebut();D.mic=atof(a);D.micB=false;}
	else if(!strcmp(c,"entend"))sourd=false;
	else if(!strcmp(c,"murmure"))Sa.force=a[0]=='1'?1:2;
	else if(!strcmp(c,"tetes"))Sa.teteB=1;
	else if(!strcmp(c,"sousol"))Sa.ouvre=1;
	else if(!strcmp(c,"lampe")){lampeQ=acteur(a);lampeN=lampeQ>=0;if(!lampeN)lampeQ=NIKO;}
	else if(!strcmp(c,"jadis"))Sa.jadis=a[0]=='1';
	else if(!strcmp(c,"nuit"))Sa.nuit=a[0]=='1';
	else if(!strcmp(c,"sil"))Sa.silF=atoi(a);
	else if(!strcmp(c,"mort"))Sa.mort=true;
	else if(!strcmp(c,"main"))Sa.main=true;
	else if(!strcmp(c,"regard"))Sa.regard=true;
	else if(!strcmp(c,"drape"))Sa.drape=true;
	else if(!strcmp(c,"yeux"))yeux=true;
	else if(!strcmp(c,"asc"))Et.ascB=atof(a);
	else if(!strcmp(c,"fige"))Et.fige=a[0]=='1';
	else if(!strcmp(c,"glace")){float X,Z;snprintf(plan,16,"vue");chW(cible,3.5f,1.25f,&vue[0],&vue[2]);vue[1]=1.55f;chW(cible,1.75f,-2.5f,&X,&Z);vue[3]=X;vue[4]=1.22f;vue[5]=Z;ac[H].tourne=true;ac[H].ta=chS(cible)>0?PI/2+.9f:-PI/2+.9f;}
	else if(!strcmp(c,"etage"))Et.num=atoi(a);
	else if(!strcmp(c,"valse"))Et.ferme=1;
	else if(!strcmp(c,"ruse")){float X,Z;snprintf(plan,16,"vue");chW(cible,.75f,-1.35f,&vue[0],&vue[2]);vue[1]=1.75f;chW(cible,1.95f,1.6f,&X,&Z);vue[3]=X;vue[4]=1.25f;vue[5]=Z;}
	else if(!strcmp(c,"odeur"))Et.odeur=atof(a);
	else if(i<0)J("ordre inconnu %s",b);
	else if(!strcmp(c,"tend"))ac[i].tend=(int)x;
	else if(!strcmp(c,"parle"))ac[i].parle=x;
	else if(!strcmp(c,"cache"))ac[i].la=false;
	else if(!strcmp(c,"assis")){float s=1;sscanf(b,"%*s %*s %*f %*f %f",&s);met(i,x,z,s*PI/2);ac[i].assis=true;ac[i].p.bas=-.4f;ac[i].p.lp[0]=ac[i].p.lp[1]=1.42f;ac[i].p.lk[0]=ac[i].p.lk[1]=1.38f;}
	else if(!strcmp(c,"debout")){met(i,x,z,i==CINQ||i==H?PI:atan2f(-x*.3f,10.5f-z));}
	else if(!strcmp(c,"va"))vers(i,x,z);
	else if(!strcmp(c,"la"))met(i,x,z,atan2f(-x*.2f,scene==ENTREE?-z:0));
	else if(!strcmp(c,"place")&&nb==2){ac[i].x=x;ac[i].z=z;ac[i].n=0;ac[i].vx=ac[i].vz=0;}
	else if(!strcmp(c,"tourne")){ac[i].cible=-1;if(ac[i].assis)return;ac[i].tourne=true;ac[i].ta=atan2f(x-ac[i].x,z-ac[i].z);}
	else if(!strcmp(c,"regarde")){ac[i].cible=acteur(e);if(!ac[i].assis)ac[i].tourne=false;}
	else if(!strcmp(c,"face"))ac[i].face=atoi(e);
	else if(!strcmp(c,"peur"))ac[i].peur=x;
	else if(!strcmp(c,"hoche"))ac[i].hoche=1.5f;
	else J("ordre inconnu %s",b);}
static bool dlgLigne(void){D.plein=false;
	while(D.p&&*D.p){const char*e=strchr(D.p,'\n');int n=e?e-D.p:(int)strlen(D.p);const char*l=D.p;D.p=e?e+1:l+n;if(n>0&&l[n-1]=='\r')n--;if(!n||*l=='#')continue;if(*l=='[')break;
		const char*b=memchr(l,'|',n);if(!b)continue;int q=b-l;const char*t=b+1;int m=l+n-t;
		if(*l=='@'){ordre(t,m);if(D.att||D.mic>0)return true;continue;}
		if(*l=='~'){D.pause=atof(t);return true;}
		char w[16]={0};memcpy(w,l,q>15?15:q);D.qui=*l=='*'?-1:acteur(w);int k=0;
		for(int i=0;i<m&&k<220;){if(!strncmp(t+i,"{nom}",5)){strcpy(D.t+k,nomC);k+=strlen(nomC);i+=5;}else if(!strncmp(t+i,"{ch}",4)){k+=snprintf(D.t+k,12,"%d",100*Et.niv+1+chNum);i+=4;}else D.t[k++]=t[i++];}
		D.t[k]=0;D.n=k;D.a=0;D.plein=true;if(D.qui>=0){parleur=D.qui;ac[D.qui].parle=k/30.f;}J("ligne %d %s",D.qui,D.t);return true;}
	return false;}
static void dlg(const char*s,void(*fin)(void)){char k[32];snprintf(k,32,"\n[%s]",s);const char*p=textes?strstr(textes,k):NULL;if(!p)J("DIALOGUE ABSENT %s",s);D.fin=fin;D.p=p?p+strlen(k):NULL;D.pause=D.mic=0;D.att=false;for(int i=0;i<2;i++)ac[i].vx=ac[i].vz=0;ac[H].vx=ac[H].vz=ac[VIDE].vx=ac[VIDE].vz=0;oeil=Sa.jadis=false;parleur=H;D.on=dlgLigne();J("dialogue %s %d",s,D.on);if(!D.on&&fin)fin();}
static void dlgFin(void){D.on=false;snprintf(plan,16,"auto");if(D.fin)D.fin();}
static void dlgSuite(void){if(!D.plein)return;if(D.a<D.n){D.a=D.n;return;}son(S_BIP,.6f);if(!dlgLigne())dlgFin();}
static void dlgMaj(float dt){
	if(D.mic>0){micLit();float av=D.mic;D.mic-=dt;if(D.mic>.5f&&av<8&&!D.micB&&micNiv>seuilM()){D.micB=entendu=true;D.mic=3.4f;Acteur*v=&ac[VIDE];v->cible=-1;v->tourne=true;v->ta=atan2f(cam.x-v->x,cam.z-v->z);J("il a entendu le joueur %.3f",micNiv);}      // il se tourne vers l'écran

#if defined(AUTOTEST)&&defined(BRUIT)
		if(av<6)micNiv=.3f;
#endif
		if(D.mic<=0){micFin();if(!dlgLigne())dlgFin();}return;}
	if(D.att){bool m=false;for(int i=0;i<NA;i++)if(ac[i].la&&ac[i].n)m=true;if(m)return;D.att=false;if(!dlgLigne())dlgFin();return;}
	if(D.pause>0){D.pause-=dt;if(D.pause<=0&&!dlgLigne())dlgFin();return;}
	if(D.plein)D.a+=dt*36;}

// ------------------------------------------------------------------ l'Incomplet : il n'a encore aucun sens, il suit toujours le même trajet
static const float R0[][2]={{0,1.25f},{0,7.05f},{2.05f,7.05f},{2.05f,10.2f},{-2.1f,10.2f},{-2.1f,7.05f},{0,7.05f}};
static const float R1[][2]={{0,14},{8,20},{10,28},{8,32},{-2,38},{-10,34},{-12,28.6f},{-7,18}};
static const float RC[][2]={{0,2.3f},{0,13.6f},{3.70f,13.6f},{3.70f,2.3f},{0,2.3f},{0,13.6f},{-3.70f,13.6f},{-3.70f,2.3f}};
static const float R2[][2]={{0,14},{8,20},{10,28},{8,32},{14,40},{12.2f,45.4f}};
static struct{const float(*r)[2];int n,i,s;float pause;bool on,aller;}W;      // aller : va-et-vient au lieu d'une boucle
static void trajet(const float(*r)[2],int n,int i,bool aller){W.r=r;W.n=n;W.i=i;W.s=1;W.pause=.8f;W.on=true;W.aller=aller;}
// après le vol, il va vers le dernier bruit : il marche de carrefour en carrefour
static const float NDF[][2]={{0,3},{0,14},{8,20},{10,28},{8,32.4f},{-2,38},{-10,34},{-12,28.6f},{-7,18},{14,40},{12,48.4f}};enum{NMAX=20};static float NDD[NMAX][2];static bool droit(float x,float z,float X,float Z);static const float(*ND)[2]=NDF;static int NN=11;
static const u8 AR[][2]={{0,1},{1,2},{2,3},{3,4},{4,5},{5,6},{6,7},{7,8},{8,1},{4,9},{9,10}};static float DN[NMAX][NMAX];
static struct{float x,z,tx,tz,calc,niv,pas,mic,cail,vol,cx,cz,rond,rx,rz;bool but,vite;int prises;}Ch;
static float seuilM(void){return fmaxf(.035f,micSeuil*4)*(Ch.prises>2?2:1);}
static void noeuds(int k){
	if(k==4){ND=NDD;NN=18;for(int i=0;i<8;i++){float x,z;chW(i,1,-1.5f,&x,&z);NDD[i][0]=0;NDD[i][1]=z;NDD[8+i][0]=x;NDD[8+i][1]=z;}NDD[16][0]=0;NDD[16][1]=31.6f;NDD[17][0]=0;NDD[17][1]=1.4f;
		for(int i=0;i<NN;i++)for(int j=0;j<NN;j++){float a=fabsf(ND[i][0]),b=fabsf(ND[j][0]);DN[i][j]=i==j?0:a+b+fabsf(ND[i][1]-ND[j][1]);}return;}
	if(k>=2){static const float NH[10][2]={{-4.4f,4.1f},{-4.2f,7.2f},{0,6},{0,10},{0,2},{-3.6f,10.6f},{3.5f,9.6f},{4,5.8f},{4,2.2f},{-2.4f,2.2f}},GS[9][2]={{-1.6f,3.6f},{4.8f,3.6f},{-4.9f,6.8f},{1.8f,6.8f},{-.3f,10},{5,10},{-5,13.2f},{3,13.2f},{-2.2f,16.4f}};      // les passages entre les étagères
		ND=NDD;NN=k==3?10:18;for(int i=0;i<NN;i++){NDD[i][0]=k==3?NH[i][0]:GS[i/2][0];NDD[i][1]=k==3?NH[i][1]:GS[i/2][1]+(i&1?1:-1);}
		for(int i=0;i<NN;i++)for(int j=i;j<NN;j++){float d=i==j?0:hypotf(ND[i][0]-ND[j][0],ND[i][1]-ND[j][1]);DN[i][j]=DN[j][i]=i==j||droit(ND[i][0],ND[i][1],ND[j][0],ND[j][1])?d:999;}
		for(int q=0;q<NN;q++)for(int i=0;i<NN;i++)for(int j=0;j<NN;j++)DN[i][j]=fminf(DN[i][j],DN[i][q]+DN[q][j]);return;}
	if(k==1){NN=12;ND=NDD;for(int i=0;i<NN;i++){NDD[i][0]=.15f;NDD[i][1]=1.5f+2.2f*i;}for(int i=0;i<NN;i++)for(int j=0;j<NN;j++)DN[i][j]=2.2f*abs(i-j);return;}NN=11;ND=NDF;
	for(int i=0;i<NN;i++)for(int j=0;j<NN;j++)DN[i][j]=i==j?0:999;for(u32 k=0;k<sizeof AR/2;k++){int i=AR[k][0],j=AR[k][1];DN[i][j]=DN[j][i]=hypotf(ND[i][0]-ND[j][0],ND[i][1]-ND[j][1]);}for(int k=0;k<NN;k++)for(int i=0;i<NN;i++)for(int j=0;j<NN;j++)DN[i][j]=fminf(DN[i][j],DN[i][k]+DN[k][j]);}
static bool droit(float x,float z,float X,float Z){float d=hypotf(X-x,Z-z);int n=d/.4f+1;for(int i=1;i<n;i++)if(!libre(x+(X-x)*i/n,z+(Z-z)*i/n))return false;return true;}
static bool chasseur(void){return etape==V_FUITE||scene==DORT||scene==SOUS||etape==S_AVEUGLE||scene==ETAGE;}
static void bruitA(float x,float z,float r){Acteur*a=&ac[VIDE];if(!chasseur()||!W.on||hypotf(x-a->x,z-a->z)>r)return;if(!Ch.vite)J("il entend %.1f %.1f",x,z);Ch.x=x;Ch.z=z;Ch.but=Ch.vite=true;Ch.calc=0;if(W.pause>.45f)W.pause=.45f;}
static void chasse(float dt){Acteur*a=&ac[VIDE];
	if(W.pause>0){W.pause-=dt;a->vx=a->vz=0;a->tourne=true;a->ta=a->a+.9f*sinf(temps*1.3f);return;}      // il écoute, la tête penchée
	if(!Ch.but){int b=-1;float m=1e9;for(int i=0;i<NN-1;i++){float d=hypotf(ND[i][0]-a->x,ND[i][1]-a->z);if(d<2||d>13||(etape==S_NIKO&&ND[i][1]<6)||!droit(a->x,a->z,ND[i][0],ND[i][1]))continue;d=scene==ETAGE?hasard(0,5)+fabsf(ND[i][1]-Et.ronde)*.55f-(i>=8&&i<16&&fabsf(a->x)<1&&Et.niv<3?3.2f:0):hasard(0,9)+hypotf(ND[i][0]-ac[H].x,ND[i][1]-ac[H].z)*.3f;if(d<m){m=d;b=i;}}if(b<0)b=4;Ch.x=ND[b][0];Ch.z=ND[b][1];Ch.but=true;Ch.vite=false;Ch.calc=0;}
	if((Ch.calc-=dt)<=0){Ch.calc=.35f;Ch.tx=Ch.x;Ch.tz=Ch.z;if(!droit(a->x,a->z,Ch.x,Ch.z)){float fin[NMAX],m=1e9;int b=-1;for(int j=0;j<NN;j++)fin[j]=droit(Ch.x,Ch.z,ND[j][0],ND[j][1])?hypotf(Ch.x-ND[j][0],Ch.z-ND[j][1]):999;
		for(int i=0;i<NN;i++){float d=hypotf(ND[i][0]-a->x,ND[i][1]-a->z);if(d<.35f||!droit(a->x,a->z,ND[i][0],ND[i][1]))continue;for(int j=0;j<NN;j++)if(fin[j]<900&&d+DN[i][j]+fin[j]<m){m=d+DN[i][j]+fin[j];b=i;}}
		if(b<0){for(int i=0;i<NN;i++){float d=hypotf(ND[i][0]-a->x,ND[i][1]-a->z);if(d>.35f&&d<m){m=d;b=i;}}}Ch.tx=ND[b][0];Ch.tz=ND[b][1];}}
	float dx=Ch.tx-a->x,dz=Ch.tz-a->z,d=hypotf(dx,dz),v=Ch.vite?etape==S_NIKO?2.9f:Et.mode?Et.niv==1?2.5f:2.8f:2.45f:1.2f;if(hypotf(Ch.x-a->x,Ch.z-a->z)<.2f){Ch.but=false;W.pause=Ch.vite?2.8f:1.4f;Ch.vite=false;a->vx=a->vz=0;return;}if(d<.15f){Ch.calc=0;return;}
	a->tourne=false;a->vx=dx/d*v;a->vz=dz/d*v;float m=fminf(1,d/(v*dt));a->x+=a->vx*dt*m;a->z+=a->vz*dt*m;}
static void majVide(float dt){Acteur*a=&ac[VIDE];if(!W.on||!a->la||D.on)return;if(chasseur()){chasse(dt);return;}
	float dx=W.r[W.i][0]-a->x,dz=W.r[W.i][1]-a->z,d=hypotf(dx,dz);
	if(W.pause>0){W.pause-=dt;a->vx=a->vz=0;a->tourne=true;a->ta=atan2f(dx,dz);return;}
	if(d<.08f){sonDe(S_CHOC,a->x,a->z,.8f);if(scene==FORET)sonDe(S_FEUILLES,a->x,a->z,.6f);W.pause=1.5f;if(W.aller){if(W.i+W.s<0||W.i+W.s>=W.n)W.s=-W.s;W.i+=W.s;}else W.i=(W.i+1)%W.n;return;}
	float v=1.12f;a->tourne=false;a->vx=dx/d*v;a->vz=dz/d*v;float m=fminf(1,d/(v*dt));a->x+=a->vx*dt*m;a->z+=a->vz*dt*m;}
static float dVide(void){return ac[VIDE].la?hypotf(ac[VIDE].x-ac[H].x,ac[VIDE].z-ac[H].z):99;}

// ------------------------------------------------------------------ déroulement
static void derriere(void){camA=ac[H].a;camP=.16f;camD=1;}
static void installe(int e);static void finVol(void);
static int dest;static void passeVers(int e,bool bruit){dest=e;va(PASSE);if(bruit)son(S_GRINCE,.35f);}
static void libreH(void){ac[H].tourne=false;ac[H].cible=-1;ac[H].face=0;derriere();}
static void finDebut(void){libreH();ac[ELIOR].cible=-1;tuto=9;}
static void finParle(void){libreH();}
static struct{float t;int k;bool bruit;}Z;
static void silence(void){memset(&Z,0,sizeof Z);micDebut();va(SILENCE);}
static void finApres(void){etape=E_APRES;suit=false;libreH();ac[ANGEL].a=PI;derriere();rep_.x=0;rep_.z=11.9f;sauve(false);tuto=0;}
static void diner(void){dlg("diner",silence);}
static void posee(void){porte=0;nAss=5;son(S_VAISSELLE,.7f);noirF=1.4f;diner();}
static void finCouloir(void){etape=E_COULOIR;ac[VIDE].a=0;trajet(R0,7,1,false);W.pause=.3f;ac[ANGEL].x=0;ac[ANGEL].z=6.5f;libreH();ac[ANGEL].a=PI;derriere();tuto=0;}
static void finEntree(void){etape=F_DEP;va(TITRE);noir=true;}
static void finForet(void){for(int i=ELIOR;i<=CINQ;i++)ac[i].cible=-1;ac[NIKO].a=0;libreH();suit=true;lampeN=true;tuto=7;rep_.x=.3f;rep_.z=4.5f;sauve(false);}
static void finCroise(void){etape=F_BATTANT;trajet(R1,8,1,false);ac[VIDE].n=0;W.pause=0;for(int i=0;i<2;i++)ac[i].peur=0;libreH();rep_.x=0;rep_.z=9.5f;}
static void finVu(void){libreH();}
static void finP1(void){sonne|=1;if(etape==F_BATTANT)etape=F_SERRURE;libreH();}

// ------------------------------------------------------------------ crochetage
static struct{float h[4],but[4],cran;bool bon[4],mis[4];int cur;bool tient;float fin;}G;
static const float NOTE[4]={.75f,.89f,1.f,1.335f};
static void gBouge(int i,float h){if(G.mis[i])return;h=clampf(h,0,1);float a=G.h[i];G.h[i]=h;G.cran+=fabsf(h-a);if(G.cran>.07f){G.cran=0;sonT(S_TIC,.35f,.7f+h*.7f);}bool b=fabsf(h-G.but[i])<.05f;if(b&&!G.bon[i])sonT(S_GOUPILLE,.8f,NOTE[i]);G.bon[i]=b;}
static void gLache(int i){if(G.mis[i])return;if(G.bon[i]){G.mis[i]=true;G.h[i]=G.but[i];sonT(S_OUVRE,.4f,1.5f);J("goupille %d",i);bool t=true;for(int k=0;k<4;k++)t&=G.mis[k];if(t){G.fin=1.2f;son(S_OUVRE,.9f);}else while(G.mis[G.cur])G.cur=(G.cur+1)&3;}else{if(G.h[i]>.05f)sonT(S_TAC,.4f,.8f);G.h[i]=0;G.bon[i]=false;}}
enum{K_ASS,K_TABLE,K_ELIOR,K_DUO,K_CINQ,K_ENTREE,I_VEIL1,I_VEIL2,I_P0,I_P1,I_P2,I_A0,I_A1,I_A2,I_PUITS,I_CLOCHE,I_GRILLE,I_PORTE,I_CAMP,I_CAMP2,N_PORTE,N_CARILLON,N_CORDE,N_ARD1,N_ARD2,N_BANC,N_SORTIE,A_ELIOR,A_ANGEL,A_CINQ,A_NIKO,A_FIC,A_FIC1,A_FIC2,A_FIC3,A_FIC4,A_EXAM,A_PORTE,A_LIT,B_TAB,B_TAB1,B_TAB2,B_GRILLE,B_ESC,X_DRAP,X_CHAISE,X_LAMPE,R_ANGEL,R_NIKO,R_BLUE,R_CINQ,R_CLES,R_SONN,R_REG,R_ASC,R_ESC,R_DISQ,T_DYN,T_CLE,T_LIFT,T_ESC,T_FOU,G_SOUV,NI};
static float iX[NI],iZ[NI];static const float iR[NI]={1.75f,2.7f,1.35f,1.5f,1.6f,.9f,1.35f,1.35f,1.15f,1.15f,1.15f,.8f,.8f,.8f,1.95f,1.5f,1.7f,1.2f,1.3f,1.3f,1.25f,1.15f,1.35f,1.1f,1.1f,1.0f,1.0f,1.3f,1.3f,1.3f,1.3f,1.2f,1.2f,1.2f,1.2f,1.2f,1.45f,1.2f,.5f,1.2f,1.2f,1.2f,1.2f,1.1f,1.2f,1.1f,1.0f,1.3f,1.3f,1.3f,1.2f,1.0f,.9f,.9f,1.3f,1.3f,1.0f,.5f,1.0f,1.3f,1.0f,.45f,1.1f};
static void lieuxCle(void){chW(cible,3.5f,-1.55f,&iX[T_CLE],&iZ[T_CLE]);}
static void lieux(void){static const float F[NI][2]={{0,8.45f},{0,14.2f},{-3.25f,8},{-2.7f,13.6f},{2.6f,12.6f},{0,.9f},{V1X,V1Z},{V2X,V2Z},{0,0},{0,0},{0,0},{0,0},{0,0},{0,0},{-12.6f,26.4f},{CLX-.9f,CLZ},{12,49.4f},{0,.2f},{-1.6f,3.6f},{1.8f,3.3f},{-4.1f,15.2f},{0,14.5f},{0,16.5f},{4.1f,1.25f},{4.1f,15.2f},{2.f,13.1f},{0,.3f},{3.05f,6.6f},{1.3f,10.7f},{3.3f,1.7f},{-1.7f,4.6f},{-4.95f,3},{-4.95f,5.2f},{-4.95f,9.6f},{4.95f,2.8f},{4.95f,5},{-5.7f,7.3f},{0,11.6f},{0,0},{-5.4f,5.2f},{5.4f,8.4f},{-5.4f,11.6f},{2.6f,19.4f},{0,.6f},{0,1.2f},{0,3.55f},{-1.2f,5.1f},{1.3f,10.4f},{4.6f,2.6f},{5.2f,3.4f},{-2.6f,10.1f},{-3.1f,7},{-3.1f,5.6f},{-3.1f,8.4f},{-2,12.3f},{3.5f,12.3f},{4.9f,8.5f},{0,0},{0,0},{0,32.4f},{0,.6f},{0,0},{0,0}};
	for(int i=0;i<NI;i++){iX[i]=F[i][0];iZ[i]=F[i][1];}for(int i=0;i<3;i++){float s=sinf(MAIS[i][2]),c=cosf(MAIS[i][2]);iX[I_P0+i]=MAIS[i][0]+s*2.05f;iZ[I_P0+i]=MAIS[i][1]+c*2.05f;iX[I_A0+i]=MAIS[i][0]+s*2.05f+c*1.25f;iZ[I_A0+i]=MAIS[i][1]+c*2.05f-s*1.25f;}}
static bool dispo(int k){if(k==G_SOUV)return souvP>=0&&!Et.scn;if((k<=K_ENTREE?MAISON:k<N_PORTE?FORET:k<A_ELIOR?CHAPELLE:k<A_LIT?HALL:k<B_TAB?DORT:k<X_DRAP?SOUS:k<R_ANGEL?EXAM:k<T_DYN?RECEP:ETAGE)!=scene||etape==S_AVEUGLE)return false;if(k>=B_TAB&&k<=B_TAB2)return !(vus2>>(8+k-B_TAB)&1);if(k>=A_FIC&&k<=A_FIC4)return etape==S_HALL&&!(vus>>(19+k-A_FIC)&1);if(k>=A_ELIOR&&k<=A_NIKO)return !(vus>>(24+k-A_ELIOR)&1);switch(k){case A_EXAM:return !(vus>>30&1);case A_LIT:return Sa.act>0;case B_ESC:return !(vus2&4)&&etape==S_SOUS;case R_ANGEL:return !(vus&2);case R_NIKO:return !(vus&4);case R_BLUE:return !(vus&8);case R_CINQ:return !(vus&16);case R_CLES:return !(vus&32);case R_REG:return !(vus&64);case R_SONN:return !(vus&128);case R_ASC:return !(vus&256);case R_DISQ:return !(vus&512)&&!(vus&128);case T_DYN:return Et.act>0;case T_FOU:return Et.fou;case T_CLE:return Et.niv==3&&!(vus>>18&1);case T_LIFT:return !Et.scn&&!(etape!=H_CLE&&Et.vues&256);case T_ESC:return (!(Et.vues&512)||(Et.niv<3&&vus>>18&1))&&!Et.scn;case X_DRAP:return !(vus2&8);case X_LAMPE:return !(vus2&128);case X_CHAISE:return !(vus2&2);case K_ASS:return etape==E_TABLE&&!porte;case K_TABLE:return porte==1;case K_ELIOR:return etape==E_TABLE&&!(vus&1);case K_DUO:return etape==E_TABLE&&!(vus&2);case K_CINQ:return etape==E_TABLE&&!(vus&4);
	case K_ENTREE:return etape==E_COULOIR;case I_CAMP:return !(vus&8)&&etape<V_FUITE;case I_CAMP2:return !(vus&16)&&etape<V_FUITE;case I_GRILLE:return etape==F_CHAPELLE;case N_PORTE:return etape==C_NEF;case N_CARILLON:return etape==C_CARILLON||(etape==C_NEF&&!(vus&2048));case N_CORDE:return etape==C_CORDE;case N_ARD1:return !(vus&4096);case N_ARD2:return !(vus&8192);case N_BANC:return !(vus&16384);case N_SORTIE:return !(vus&32768);
	case I_PUITS:return !(vus&32);case I_P0:return !(vus&64)&&!sourd;case I_P2:return !(vus&128)&&!sourd;case I_P1:return etape==F_BATTANT||etape==F_SERRURE;
	case I_CLOCHE:return etape==F_PORTE||(etape<F_PORTE&&!(vus&256));case I_VEIL1:case I_VEIL2:return etape>=F_BATTANT;case I_PORTE:return !(vus&512)&&etape<V_FUITE;default:return true;}}
static const char*nomI(int k){static char b[48];static const char*N[NI]={"Prendre les assiettes","Poser sur la table","Parler à Elior","Parler à Niko et Blue","Parler à elle","Ouvrir la porte","","","Écouter à la porte","Écouter à la porte","Écouter à la porte","Lire l'ardoise","Lire l'ardoise","Lire l'ardoise","Regarder dans le puits","Regarder la cloche","Ouvrir la grille","Regarder la porte","Parler à Angel et Elior","Parler à elle","Écouter à la porte","Regarder les petites cloches","Tirer la corde","Lire l'ardoise","Lire l'ardoise","Regarder le premier rang","Ouvrir la porte","Parler à Elior","Parler à Angel","","Parler à Niko","Ouvrir le meuble","Ouvrir le meuble","Ouvrir le meuble","Ouvrir le meuble","Ouvrir le meuble","Regarder la porte","Ouvrir la porte","","Regarder le tableau","Regarder le tableau","Regarder le tableau","Composer le code","Remonter","Soulever le drap","S'asseoir","Regarder la lampe","Parler à Angel","Parler à Niko","Parler à Blue","","Regarder les clés","Sonner","Lire le registre","Entrer dans l'ascenseur","Monter l'escalier","Regarder le disque","","Prendre la clé","Entrer dans l'ascenseur","Redescendre","","Ramasser"};
	if(k==A_LIT)return Sa.act==1?"Lire la plaque":Sa.act==2?"Se cacher dessous":Sa.u>0?"Reprendre le lit":"Pousser le lit";if(k==T_ESC&&Et.niv<3)return vus>>18&1?"Ouvrir la grille":"Regarder la grille";if(k==T_FOU)return Et.niv==1?"Ouvrir le tiroir":"Tendre la main";if(k==T_DYN)return Et.act==1?"Lire la carte":"Se cacher dans l'armoire";if(k==R_ASC&&!(vus&128))return "Regarder l'ascenseur";if(k==K_CINQ||k==I_CAMP2||k==A_CINQ||k==R_CINQ){snprintf(b,48,"Parler à %s",nomC);return b;}if(k==I_VEIL1||k==I_VEIL2){int h=huile[k-I_VEIL1];if(!h)return "Plus d'huile";snprintf(b,48,"Allumer la veilleuse (%d)",h);return b;}if(k==I_P1&&etape==F_SERRURE)return "Crocheter la serrure";if(k==I_CLOCHE&&etape==F_PORTE)return "Accrocher le battant";if(k==N_CARILLON&&etape==C_CARILLON)return "Jouer l'air";return N[k];}
static float flamme[2];
static void crochete(void){memset(&G,0,sizeof G);for(int i=0;i<4;i++)G.but[i]=hasard(.38f,.88f);snprintf(plan,16,"vue");float s=sinf(MAIS[1][2]),c=cosf(MAIS[1][2]),X=iX[I_P1],Z=iZ[I_P1];vue[0]=X+s*1.0f+c*.95f;vue[1]=1.55f;vue[2]=Z+c*1.0f-s*.95f;vue[3]=X-s*.6f-c*.25f;vue[4]=1.05f;vue[5]=Z-c*.6f+s*.25f;
	Acteur*n=&ac[NIKO];n->x=X+s*.22f;n->z=Z+c*.22f;n->vx=n->vz=0;n->tourne=true;n->ta=MAIS[1][2]+PI;ac[BLUE].vx=ac[BLUE].vz=0;va(CROCHET);}
static void finBattant(void){etape=F_PORTE;porte=5;libreH();tuto=0;}
static void gMaj(float dt,u32 kd,touchPosition tp){u32 h=hidKeysHeld();
	if(G.fin>0){G.fin-=dt;if(G.fin<=0){va(JEU);dlg("battant",finBattant);}return;}
	if(h&KEY_TOUCH){if(kd&KEY_TOUCH){int i=(tp.px-32)/64;if(tp.px>=32&&i<4&&tp.py>30&&tp.py<200&&!G.mis[i]){G.cur=i;G.tient=true;}}if(G.tient)gBouge(G.cur,(178-tp.py)/110.f);return;}
	if(G.tient){G.tient=false;gLache(G.cur);return;}
	if(kd&(KEY_LEFT|KEY_RIGHT)){if(!G.mis[G.cur]){G.h[G.cur]=0;G.bon[G.cur]=false;}do G.cur=(G.cur+(kd&KEY_RIGHT?1:3))&3;while(G.mis[G.cur]);}
	if(h&(KEY_UP|KEY_DOWN))gBouge(G.cur,G.h[G.cur]+(h&KEY_UP?.42f:-.42f)*dt);if(kd&KEY_A)gLache(G.cur);if(kd&KEY_B){va(JEU);snprintf(plan,16,"auto");libreH();}}
// la cloche : on tire la corde au stylet, trois fois
static struct{float ang,v,corde,y0,att,fin;int n;bool tient;}C;
static void finCloche(void){etape=F_CHAPELLE;ouverte=1;barr=1;met(VIDE,0,14,0);trajet(R2,6,1,true);W.pause=2.5f;libreH();ac[NIKO].a=.3f;derriere();rep_.x=8.6f;rep_.z=31.4f;}
static void tireDebut(void){memset(&C,0,sizeof C);porte=0;sonne|=2;va(TIRE);snprintf(plan,16,"vue");static const float V[6]={7.9f,1.35f,32.6f,11.2f,1.75f,30.9f};memcpy(vue,V,sizeof V);ac[NIKO].x=CLX-1.1f;ac[NIKO].z=CLZ+.1f;ac[NIKO].tourne=true;ac[NIKO].ta=PI/2;ac[BLUE].x=9.3f;ac[BLUE].z=28.9f;ac[BLUE].vx=ac[BLUE].vz=0;ac[BLUE].tourne=true;ac[BLUE].ta=.9f;}
static void tireMaj(float dt,u32 kd,touchPosition tp){u32 h=hidKeysHeld();float but=0;C.att=fmaxf(0,C.att-dt);
	if(h&KEY_TOUCH){if(kd&KEY_TOUCH){C.tient=true;C.y0=tp.py;}if(C.tient)but=clampf((tp.py-C.y0)/95.f,0,1);}else C.tient=false;if(h&(KEY_DOWN|KEY_A))but=1;
#ifdef AUTOTEST
	if(fmodf(tEtat,2.2f)>1.2f)but=1;
#endif
	C.corde+=clampf(but-C.corde,-dt*2.2f,dt*2.2f);if(C.n<3&&C.corde>.95f&&C.att<=0){C.n++;C.att=1.0f;C.v+=2.5f;son(S_CORDE,.6f);J("cloche %d",C.n);}
	float a0=C.ang;C.v+=(-C.ang*9.5f-C.v*.35f)*dt;C.ang+=C.v*dt;static float muet;muet=fmaxf(0,muet-dt);if(((a0<.34f&&C.ang>=.34f)||(a0>-.34f&&C.ang<=-.34f))&&muet<=0){muet=.7f;son(S_GCLOCHE,.95f);ac[NIKO].peur=.8f;}
	if(C.n>=3&&(C.fin+=dt)>3.4f){va(JEU);if(scene==CHAPELLE)dlg("vol",finVol);else dlg("cloche",finCloche);}}
static void tireChapelle(void){memset(&C,0,sizeof C);va(TIRE);snprintf(plan,16,"vue");static const float V[6]={1.15f,2.25f,17.35f,-.12f,1.45f,13.6f};memcpy(vue,V,sizeof V);Acteur*n=&ac[NIKO],*b=&ac[BLUE];n->x=-.62f;n->z=16.5f;n->vx=n->vz=0;n->tourne=true;n->ta=PI/2;b->x=.05f;b->z=14.2f;b->vx=b->vz=0;b->a=0;b->tourne=true;b->ta=0;
	W.on=false;met(VIDE,0,2.4f,0);vers(VIDE,0,11.4f);}      // il remonte l'allée pendant qu'on sonne
// le carillon : rejouer les cinq notes entendues derrière la porte, sur quatre cloches
static struct{float amp[4],ph,air,fin;int h[5],n,cur;}K;static const float RN[4]={.749f,1.f,1.1225f,1.189f};static const u8 AIR[5]={1,3,2,1,0};static const float TA[5]={.15f,.70f,1.25f,1.80f,2.90f},XB[4]={-.66f,-.22f,.22f,.66f};
static int cloN(int i){return 3-i;}                                // la caméra est derrière la table : la gauche de l'écran est du côté des x positifs
static void carDebut(void){memset(&K,0,sizeof K);for(int i=0;i<5;i++)K.h[i]=-1;va(CARILLON);snprintf(plan,16,"vue");static const float V[6]={.35f,2.0f,16.9f,-.02f,1.36f,14.7f};memcpy(vue,V,sizeof V);Acteur*n=&ac[NIKO],*b=&ac[BLUE];n->x=0;n->z=14.42f;n->vx=n->vz=0;n->tourne=true;n->ta=0;b->x=-1.75f;b->z=14.6f;b->vx=b->vz=0;b->tourne=true;b->ta=1.2f;}
static void carSonne(int i){if(K.fin>0)return;sonT(S_NOTE,.9f,RN[i]);K.amp[i]=1;K.cur=i;K.n++;K.air=0;for(int k=0;k<4;k++)K.h[k]=K.h[k+1];K.h[4]=i;bool ok=true;for(int k=0;k<5;k++)ok&=K.h[k]==AIR[k];J("note %d %d",i,ok);if(ok)K.fin=2.2f;}
static void carAir(void){if(K.fin>0||K.air>0)return;son(S_FREDON,.9f);ac[BLUE].parle=3.6f;K.air=.01f;}
static void finCarillon(void){etape=C_CORDE;cordeL=1;libreH();rep_.x=0;rep_.z=14.42f;sauve(false);}
static void carMaj(float dt,u32 kd,touchPosition tp){for(int i=0;i<4;i++)K.amp[i]=fmaxf(0,K.amp[i]-dt*.45f);
	if(K.air>0){float a=K.air;K.air+=dt;if(K.n>=12)for(int k=0;k<5;k++)if(a<TA[k]&&K.air>=TA[k])K.amp[AIR[k]]=.6f;if(K.air>3.9f)K.air=0;}      // après douze notes ratées, les cloches de l'air bougent toutes seules
	if(K.fin>0){if((K.fin-=dt)<=0){va(JEU);dlg("carillon",finCarillon);}return;}
	if(kd&KEY_TOUCH){if(tp.py>36&&tp.py<170)carSonne(clampf((tp.px-16)/72,0,3));else if(tp.py>=176&&tp.px<200)carAir();else if(tp.py>=176){kd|=KEY_B;}}
	if(kd&KEY_LEFT)K.cur=(K.cur+3)&3;if(kd&KEY_RIGHT)K.cur=(K.cur+1)&3;if(kd&KEY_A)carSonne(K.cur);if(kd&KEY_X)carAir();if(kd&KEY_B){va(JEU);snprintf(plan,16,"auto");libreH();}
#ifdef AUTOTEST
	static float w;static int k;if((w+=dt)>.8f){w=0;if(K.n<6)carSonne(K.n&3);else{static int j;if(j==0&&k<1){carAir();k=1;w=-3.5f;}else carSonne(AIR[j++%5]);}}
#endif
}
static void finLit(void);static void pris(void);
static void pousP(float*x,float*z){litB(x,z);if(Sa.u>PL1&&Sa.u<PL1+PL2)*z+=.98f;else *x+=1.34f;}      // où se tient Blue pour pousser
static bool robA;
static void pousDebut(void){va(POUSSE);Sa.grin=0;ac[H].vx=ac[H].vz=0;tuto=0;J("pousse u %.1f",Sa.u);}
static void pousMaj(float dt,u32 kd){Acteur*n=&ac[H];u32 h=hidKeysHeld();bool ap=(h&(KEY_A|KEY_TOUCH|KEY_UP))||robA;float x,z;
	if(kd&KEY_B){n->tend=0;n->vx=n->vz=0;va(JEU);return;}
	if(ap&&tEtat>.25f){Sa.u=fminf(PLT,Sa.u+dt*.85f);if((Sa.grin-=dt)<0){Sa.grin=.47f;sonT(S_ROULE,.55f,hasard(.92f,1.08f));if(!Sa.parle&&Sa.grace<=0){bruitT=1.2f;pousP(&x,&z);bruitA(x,z,60);}}}
	pousP(&x,&z);n->x+=clampf(x-n->x,-dt*2,dt*2);n->z+=clampf(z-n->z,-dt*2,dt*2);bool m=Sa.u>PL1&&Sa.u<PL1+PL2;n->tend=1;n->tourne=true;n->ta=m?PI:-PI/2;n->vx=ap&&!m?-.8f:0;n->vz=ap&&m?-.8f:0;Ch.niv=ap?1:0;
	if(Sa.u>=PLT){n->tend=0;n->vx=n->vz=0;W.on=false;va(JEU);dlg("lit",finLit);return;}
	if(W.on&&dVide()<.74f){n->tend=0;va(JEU);pris();}}
// la grille : trois chiffres, écrits autrefois sur les tableaux
static void pris(void);static void finGrille(void);static void finExam(void);
static int chiffre(int i){u32 h=2166136261u;for(const char*p=nomC;*p;p++)h=(h^(u8)*p)*16777619u;h^=(u32)(micSeuil*1e6f);h*=2654435761u;return 1+(h>>(i*7+3))%9;}      // différents pour chaque partie
static struct{int d[3],cur;float non;}Gr;
static void grilleDebut(void){Gr.non=0;ac[H].x=2.55f;ac[H].z=19.1f;ac[H].ta=0;va(CODEG);snprintf(plan,16,"vue");static const float V[6]={3.6f,1.72f,19.8f,2.35f,1.2f,17.8f};memcpy(vue,V,sizeof V);}
static void grilleOK(void){bool b=true;for(int i=0;i<3;i++)b&=Gr.d[i]==chiffre(i);J("code %d%d%d %d",Gr.d[0],Gr.d[1],Gr.d[2],b);if(b){son(S_OUVRE,1);W.on=false;va(JEU);dlg("grille",finGrille);}else{Gr.non=1.2f;son(S_GRINCE,.9f);bruitT=1.2f;bruitA(ac[H].x,ac[H].z,60);}}
static void grilleMaj(float dt,u32 kd,touchPosition tp){Gr.non=fmaxf(0,Gr.non-dt);
	if(kd&KEY_LEFT)Gr.cur=(Gr.cur+2)%3;if(kd&KEY_RIGHT)Gr.cur=(Gr.cur+1)%3;int m=(kd&KEY_UP?1:0)-(kd&KEY_DOWN?1:0);
	if(kd&KEY_TOUCH){if(tp.py>=178){if(tp.px<190)kd|=KEY_A;else kd|=KEY_B;}else if(tp.px>=46&&tp.px<274&&tp.py>24){Gr.cur=clampf((tp.px-46)/76,0,2);m=tp.py<100?1:-1;}}
	if(m){Gr.d[Gr.cur]=(Gr.d[Gr.cur]+m+10)%10;sonT(S_TAC,.35f,1.3f);}if(kd&KEY_A)grilleOK();else if(kd&KEY_B){va(JEU);libreH();}
	if(etat==CODEG&&W.on&&dVide()<.8f){va(JEU);pris();}}
// l'examen de la vue. À la dernière ligne, ce n'est plus une lettre. L'image de la caméra reste dans la console.
#define PHW 256
#define PHH 192
#define PHF DOS "/photo.bin"
static C3D_Tex photoT;static u16*camBuf,*phBuf,*phVue;static bool camOK,phDemande;static Handle camEv,camErr;static u32 camTr;static float oeX=32,oeY=18,oeS=13;
static void photoTex(const u16*b){u16*d=photoT.data;for(int y=0;y<PHH;y++)for(int x=0;x<PHW;x++){int m=(x&1)|(y&1)<<1|(x&2)<<1|(y&2)<<2|(x&4)<<2|(y&4)<<3;d[(((y>>3)*32+(x>>3))<<6)+m]=b[y*PHW+x];}C3D_TexFlush(&photoT);}
static void photoVide(void){for(int y=0;y<PHH;y++)for(int x=0;x<PHW;x++){float a=(x-128)/40.f,b=(y-86)/52.f,c=(x-128)/88.f,d=(y-200)/60.f;bool o=a*a+b*b<1||c*c+d*d<1;int v=o?9:4;phBuf[y*PHW+x]=v<<11|(v*2)<<5|v;}}      // pas de caméra : une silhouette
static void camDebut(void){camOK=false;if(!phBuf)return;if(!camBuf)camBuf=memalign(0x1000,PHW*PHH*2);if(!camBuf||R_FAILED(camInit()))return;Result q=0;
	q|=CAMU_SetSize(SELECT_IN1,SIZE_DS_LCD,CONTEXT_A);q|=CAMU_SetOutputFormat(SELECT_IN1,OUTPUT_RGB_565,CONTEXT_A);CAMU_SetFrameRate(SELECT_IN1,FRAME_RATE_15);CAMU_SetNoiseFilter(SELECT_IN1,true);CAMU_SetAutoExposure(SELECT_IN1,true);CAMU_SetAutoWhiteBalance(SELECT_IN1,true);
	CAMU_SetTrimming(PORT_CAM1,false);q|=CAMU_GetMaxBytes(&camTr,PHW,PHH);q|=CAMU_SetTransferBytes(PORT_CAM1,camTr,PHW,PHH);q|=CAMU_Activate(SELECT_IN1);q|=CAMU_GetBufferErrorInterruptEvent(&camErr,PORT_CAM1);q|=CAMU_ClearBuffer(PORT_CAM1);
	q|=CAMU_SetReceiving(&camEv,camBuf,PORT_CAM1,PHW*PHH*2,(s16)camTr);q|=CAMU_StartCapture(PORT_CAM1);J("camera %lx",(unsigned long)q);
	if(R_FAILED(q)){CAMU_StopCapture(PORT_CAM1);CAMU_Activate(SELECT_NONE);camExit();return;}camOK=true;}
static bool camImage(void){if(!camOK)return false;
	if(svcWaitSynchronization(camErr,0)==0){if(camEv){svcCloseHandle(camEv);camEv=0;}CAMU_ClearBuffer(PORT_CAM1);CAMU_SetReceiving(&camEv,camBuf,PORT_CAM1,PHW*PHH*2,(s16)camTr);CAMU_StartCapture(PORT_CAM1);return false;}
	if(!camEv||svcWaitSynchronization(camEv,0)!=0)return false;svcCloseHandle(camEv);camEv=0;GSPGPU_InvalidateDataCache(camBuf,PHW*PHH*2);memcpy(phBuf,camBuf,PHW*PHH*2);CAMU_SetReceiving(&camEv,camBuf,PORT_CAM1,PHW*PHH*2,(s16)camTr);return true;}
static void camFin(void){if(!camOK)return;camOK=false;CAMU_StopCapture(PORT_CAM1);bool b=true;for(int i=0;i<40&&b;i++){if(R_FAILED(CAMU_IsBusy(&b,PORT_CAM1)))break;svcSleepThread(2000000);}CAMU_ClearBuffer(PORT_CAM1);CAMU_Activate(SELECT_NONE);if(camEv){svcCloseHandle(camEv);camEv=0;}if(camErr){svcCloseHandle(camErr);camErr=0;}camExit();}
static void trouveYeux(void){                                      // deux taches sombres à la même hauteur, avec du clair entre elles et dessous
	static u16 I[49][65];for(int y=0;y<48;y++){int l=0;for(int x=0;x<64;x++){int g=0;for(int k=0;k<4;k++){int p=phBuf[(y*4+(k>>1)*2)*PHW+x*4+(k&1)*2];g+=(p>>11)+((p>>5&63))+(p&31);}l+=g>>2;I[y+1][x+1]=I[y][x+1]+l;}}
#define BO(x,y,w,h) ((int)(u16)(I[(y)+(h)][(x)+(w)]-I[(y)][(x)+(w)]-I[(y)+(h)][(x)]+I[(y)][(x)]))
	float m=0;int bx=0,by=0,bs=0;for(int S=8;S<=20;S+=2){int w=S*3/8<3?3:S*3/8,h=w*2/3<2?2:w*2/3;for(int y=8;y<34;y++)for(int c=16;c<=48;c++){int g=c-S/2-w/2,d=c+S/2-w/2;if(g<1||d+w>62||y+h*4>47||y-h<1)continue;float A=w*h,a=BO(g,y,w,h)/A,b=BO(d,y,w,h)/A,j=(BO(g,y+h*2,w,h)+BO(d,y+h*2,w,h))/(2*A),n=BO(c-1,y,2,h*2)/(4.f*h),f=BO(c-w/2,y-h,w,h)/A;
		float q=fminf(fminf(j,n)-fmaxf(a,b),f-fmaxf(a,b)+6)-fabsf(a-b)*.7f-hypotf(c-32,y-19)*.10f;if(q>m){m=q;bx=c;by=y+h/2;bs=S;}}}
	if(m>5){oeX=lerp(oeX,bx,.35f);oeY=lerp(oeY,by,.35f);oeS=lerp(oeS,bs,.25f);}}
static void aveugleImage(void){                                    // image pâle, et deux yeux recouverts de blanc
	float rx=oeS*4*.27f,ry=oeS*4*.165f,cy=oeY*4;for(int y=0;y<PHH;y++)for(int x=0;x<PHW;x++){int p=phBuf[y*PHW+x],r=(p>>11)*8,g=(p>>5&63)*4,b=(p&31)*8,l=(r*3+g*5+b)/9;float v=1-.55f*(((x-128)*(x-128))/16384.f+((y-96)*(y-96))/9216.f);r=(r+l*3)/4*v*.92f;g=(g+l*3)/4*v*.96f;b=(b+l*3)/4*v*.90f;
		for(int k=-1;k<2;k+=2){float dx=(x-(oeX+k*oeS*.5f)*4)/rx,dy=(y-cy)/ry,d=dx*dx+dy*dy;if(d<1.3f){float q=clampf((1.3f-d)*2.4f,0,1),e=236-26*dy*dy-14*dx*dx;r=lerp(r,e,q);g=lerp(g,e,q);b=lerp(b,e*.97f,q);}}
		r=r<0?0:r>255?255:r;g=g<0?0:g>255?255:g;b=b<0?0:b>255?255:b;phVue[y*PHW+(PHW-1-x)]=(r>>3)<<11|(g>>2)<<5|b>>3;}photoTex(phVue);}      // en miroir
static const char MOT[]="REGARDE";static struct{int n,sel,ph;float t,non;char ch[4];}Le;
static void photoEcrit(void){FILE*f=fopen(PHF,"wb");if(f){fwrite(phBuf,2,PHW*PHH,f);fclose(f);}}
static void photoSauve(void){if(!svT){photoEcrit();return;}svPhoto=true;LightEvent_Signal(&svDit);}      // elle resservira, plus loin
static void lettresTire(void){static const char A[]="BDFGHKLMNPRSTVEA";int b=rand()&3;for(int i=0;i<4;i++){char c;bool ok;do{c=A[rand()&15];ok=c!=MOT[Le.n];for(int j=0;j<i;j++)ok&=Le.ch[j]!=c;}while(!ok);Le.ch[i]=c;}Le.ch[b]=MOT[Le.n];Le.sel=0;}
static void lettresDebut(void){memset(&Le,0,sizeof Le);lettresTire();va(LETTRES);son(S_FOCUS,.7f);}
static void lettre(int i){if(Le.ph||Le.non>0)return;Le.sel=i;J("lettre %c",Le.ch[i]);if(Le.ch[i]!=MOT[Le.n]){Le.non=1.1f;son(S_TAC,1);return;}son(S_BIP,.8f);Le.n++;if(Le.n==4)camDebut();if(Le.n==7){Le.ph=1;Le.t=0;son(S_CLAQUE,.8f);}else lettresTire();}
static void lettresMaj(float dt,u32 kd,touchPosition tp){Le.non=fmaxf(0,Le.non-dt);Le.t+=dt;
	if(camOK&&Le.ph<3&&camImage()){trouveYeux();if(Le.ph==2)aveugleImage();}
	if(!Le.ph){if(kd&KEY_LEFT)Le.sel=(Le.sel+3)&3;if(kd&KEY_RIGHT)Le.sel=(Le.sel+1)&3;if(kd&KEY_A)lettre(Le.sel);if(kd&KEY_TOUCH&&tp.py>70&&tp.py<180)lettre(clampf((tp.px-16)/72,0,3));return;}
	if(Le.ph==1&&Le.t>2.6f){Le.ph=2;Le.t=0;if(phBuf){if(!camOK){photoVide();oeX=32;oeY=20;oeS=13;}aveugleImage();}son(S_PRISE,.8f);J("image camera %d yeux %.0f %.0f %.0f",camOK,oeX,oeY,oeS);}
	else if(Le.ph==2&&Le.t>4.2f){Le.ph=3;Le.t=0;son(S_CLAQUE,.9f);if(camOK){camFin();phDemande=true;photoSauve();}}
	else if(Le.ph==3&&Le.t>1.8f){va(JEU);dlg("examfin",finExam);}}
// le code des mains
static struct{int q,n;float t,p;}Mn;static void finMain1(void);
static void mainDebut(void){Mn.n=0;Mn.t=0;Mn.p=0;va(MAIN);snprintf(plan,16,"vue");static const float V[6]={-1.7f,1.5f,3.0f,.15f,1.02f,1.2f};memcpy(vue,V,sizeof V);}
static void mainMaj(float dt,u32 kd){Mn.p=fmaxf(0,Mn.p-dt*2.6f);if(tEtat>.5f&&kd&(KEY_R|KEY_L|KEY_A|KEY_TOUCH)){Mn.n++;Mn.t=0;Mn.p=1;son(S_COEUR,.8f);}else if(Mn.n)Mn.t+=dt;
	if(Mn.n&&Mn.t>1.35f){int q=Mn.q++;J("mains %d : %d",q,Mn.n);va(JEU);dlg(Mn.n>2?"main_rien":q?Mn.n==1?"main_peuroui":"main_peurnon":Mn.n==1?"main_oui":"main_non",finMain1);}}
static void scareDebut(void);
static void placeV(void){                                           // loin de l'endroit où on reprend
	if(scene==ETAGE){Sa.cache=Et.sait=Et.mode=Et.vise=false;Et.vu=0;W.r=NULL;if(Et.scn){scareDebut();return;}met(VIDE,0,rep_.z<17?fminf(rep_.z+24,31.4f):fmaxf(rep_.z-24,1.6f),rep_.z<17?PI:0);Ch.but=Ch.vite=false;Ch.calc=0;W.on=true;W.pause=2;return;}
	if(scene==CHAPELLE){if(rep_.z<8){met(VIDE,0,13.6f,PI);trajet(RC,8,2,false);}else{met(VIDE,0,2.3f,0);trajet(RC,8,1,false);}return;}
	if(scene==SOUS||etape==S_AVEUGLE){W.r=NULL;bool h=scene==HALL;if(h)met(VIDE,4,5.8f,-1.5f);else if(rep_.z<10.8f)met(VIDE,3,14.2f,PI);else met(VIDE,-1.6f,2.4f,0);Ch.but=Ch.vite=false;Ch.calc=0;W.on=true;W.pause=2;return;}
	if(scene==DORT){Sa.cache=false;W.r=NULL;if(etape==S_NIKO){ac[VIDE].la=W.on=false;tuto=7;return;}met(VIDE,.15f,19,0);Ch.but=false;Ch.vite=false;Ch.calc=0;W.on=true;W.pause=2;return;}
	bool b=rep_.z>40;if(b){met(VIDE,9.5f,31.6f,.6f);Ch.x=9.5f;Ch.z=31.5f;}else if(rep_.z>20){met(VIDE,1,15,0);Ch.x=0;Ch.z=14;}else{met(VIDE,10,27,PI);Ch.x=8;Ch.z=20;}Ch.but=true;Ch.vite=false;Ch.calc=0;Ch.vol=Ch.rond=0;W.r=NULL;W.on=true;W.pause=b?9:2;}
static void scareDebut(void);
static void pris(void){if(etat!=JEU||D.on)return;prises++;J("PRIS en %.1f %.1f etape %d",ac[H].x,ac[H].z,etape);ac[H].vx=ac[H].vz=0;oeil=Sa.jadis=false;Sa.jk=0;va(PRIS);}
static void reprise(void){ac[H].x=rep_.x;ac[H].z=rep_.z;ac[H].a=scene==MAISON?PI:scene==CHAPELLE&&rep_.z<3?PI/2:(etape==V_FUITE&&rep_.z>40)||etape==S_NIKO?PI:etape==S_AVEUGLE?PI/2:0;Acteur*b=&ac[BLUE];if(suit){b->x=rep_.x-.6f;b->z=rep_.z-.7f;b->vx=b->vz=0;}
	if(scene==CHAPELLE||chasseur()){Ch.prises++;placeV();}else if(scene==MAISON){met(VIDE,0,1.3f,0);trajet(R0,7,1,false);}else if(ouverte){met(VIDE,0,14,0);trajet(R2,6,1,true);}else{met(VIDE,-2,38,0);trajet(R1,8,5,false);if(rep_.z>25){met(VIDE,-12,28.6f,0);trajet(R1,8,7,false);}}
	W.pause=3;if(etape==V_FUITE)W.pause=fmaxf(W.pause,3);derriere();noirF=1.6f;va(JEU);}
// ------------------------------------------------------------------ le grand hôtel : on joue Elior
static int armoireVers(int k){int b=-1;float m=1e9;for(int i=0;i<8;i++){if(i==k)continue;float x,z,X,Z;chW(k,2.6f,1.4f,&x,&z);chW(i,2.6f,1.4f,&X,&Z);float d=hypotf(X-x,Z-z),v=hypotf(X-ac[VIDE].x,Z-ac[VIDE].z);d-=fminf(v,9)*.9f;if(hypotf(X-x,Z-z)<10.5f&&d<m){m=d;b=i;}}return b;}
static void entreArm(int k){Acteur*n=&ac[H];Et.arm=k;Sa.cache=true;Et.cam=0;chW(k,2.6f,1.40f,&Sa.sx,&Sa.sz);chW(k,2.6f,2.05f,&n->x,&n->z);n->a=n->ta=chS(k)>0?PI:0;n->tourne=true;n->vx=n->vz=0;lampeN=false;Et.vise=false;}
static void scareDebut(void){                                      // la clé est prise : il arrive par le couloir
	float x,z,s=chS(cible);chW(cible,1,-1.5f,&x,&z);Et.scn=1;Et.t=0;Et.sait=Et.mode=false;Et.vu=0;W.on=false;met(VIDE,0,z-9.5f*s,s>0?0:PI);vers(VIDE,0,z);vers(VIDE,x,z);}
static void finCleA(void){vus|=1<<18;libreH();rep_.x=ac[H].x;rep_.z=ac[H].z;rep_.etape=etape;sauve(false);scareDebut();tuto=0;}
static void finRuse(void){etape=H_CLE;Et.scn=0;libreH();int k=armoireVers(cible);entreArm(k);rep_.x=Sa.sx;rep_.z=Sa.sz;float x,z;chW(cible,1.2f,.6f,&x,&z);met(VIDE,x,z,0);Ch.but=Ch.vite=false;Ch.calc=0;W.r=NULL;W.on=true;W.pause=4;ac[H].x=Sa.sx;ac[H].z=Sa.sz;sauve(false);entreArm(k);Et.saut=2;}
static void finEtage(void){libreH();ac[H].x=rep_.x=0;ac[H].z=rep_.z=1.6f;ac[H].a=0;derriere();placeV();Ch.mic=3;tuto=9;sauve(false);}
static void finCarte(void){libreH();}
static void finHotel(void){etape=E_FIN4;noir=true;va(FIN);sauve(true);J("FIN atteinte t %.0f prises %d",tJeu,prises);}
static void guette(float dt){if(Et.ronde<1)Et.ronde=ac[VIDE].z<16?30:3;if(fabsf(ac[VIDE].z-Et.ronde)<4)Et.ronde=Et.ronde>16?3:30;      // il fait des rondes, d'un bout à l'autre
                                      // il voit : ta lampe de très loin, tes gestes de près, et rien derrière lui
	Acteur*n=&ac[H],*a=&ac[VIDE];if(!W.on){Et.vu=fmaxf(0,Et.vu-dt);return;}float d=dVide(),q=hypotf(n->vx,n->vz),da=fabsf(angd(a->a,atan2f(n->x-a->x,n->z-a->z))),P=lampeN?22:Et.mode?13:q>2.3f?8:q>.3f?5.2f:3.f;
	bool v=!Sa.cache&&d<P&&(da<1.05f||(lampeN&&d<6)||(Et.mode&&da<1.9f))&&ligneEt(a->x,a->z,n->x,n->z);
	if(v){Et.vu=fminf(1,Et.vu+dt*lerp(3.f,.55f,d/P));Et.perd=0;}else{Et.vu=fmaxf(0,Et.vu-dt*.35f);Et.perd+=dt;}
	if(Et.vu>=1&&!Et.mode){Et.mode=true;son(S_CHOC,.9f);secousse=.6f;J("il voit a %.1f lampe %d",d,lampeN);}
	if(Et.sait){Ch.x=Sa.sx;Ch.z=Sa.sz;Ch.but=Ch.vite=true;W.pause=0;if(hypotf(a->x-Sa.sx,a->z-Sa.sz)<.5f){n->x=Sa.sx;n->z=Sa.sz;Sa.cache=false;pris();}return;}
	if(Et.mode){if(v||Et.perd<.7f){Ch.x=n->x;Ch.z=n->z;Ch.but=Ch.vite=true;W.pause=0;}else if(!Ch.but){Et.mode=false;Et.vu=.3f;}}}
static bool scareMaj(float dt){Acteur*n=&ac[H],*a=&ac[VIDE];float x,z;Et.t+=dt;Et.odeur=1;
	if(Et.scn==1){if(a->n)return false;if(!Sa.cache||Et.arm!=cible){Sa.cache=false;pris();return true;}Et.scn=2;Et.t=0;chW(cible,1.7f,.5f,&x,&z);vers(VIDE,x,z);chW(cible,1.9f,1.12f,&x,&z);vers(VIDE,x,z);chW(cible,2.6f,1.12f,&x,&z);vers(VIDE,x,z);micDebut();return false;}
	if(Et.scn==2){if(a->n){Et.t=0;return false;}a->tourne=true;a->ta=chS(cible)>0?0:PI;micLit();if(Et.t>1.2f&&micNiv>seuilM()){J("souffle entendu %.3f",micNiv);entendu=true;n->x=Sa.sx;n->z=Sa.sz;Sa.cache=false;pris();return true;}if(Et.t>5.2f){Et.scn=3;Et.t=0;}return false;}      // le visage dans la fente
	if(Et.scn==3){                                               // Elior ferme les yeux : on entend des pas qui s'éloignent
		static float p;if(Et.t<.1f)p=1.1f;if(a->la&&Et.t>.6f){chW(cible,1.34f,2.08f,&x,&z);met(VIDE,x,z,chS(cible)*PI/2);}if(Et.t>p&&p<5.6f){p+=.56f;float v=.75f*(1-(p-1.6f)/4.6f);if(v>.03f)sonP(S_PAS,v*1.1f,v*.5f);}if(Et.t>6.8f){Et.scn=4;Et.t=0;son(S_ARMOIRE,.15f);}return false;}
	if(Et.scn==4){if(E.ok&&Et.t>.8f){n->x=Sa.sx;n->z=Sa.sz;Sa.cache=false;pris();return true;}
		if(E.oeil&&Et.t>.8f){Sa.cache=false;son(S_SAUT,1);Et.flash=1;chW(armoireVers(cible),2.6f,1.4f,&n->x,&n->z);Et.scn=0;micFin();dlg("ruse",finRuse);return true;}}
	return false;}
static bool hotelMaj(float dt){Acteur*n=&ac[H];float q=hypotf(n->vx,n->vz);Et.saut=fmaxf(0,Et.saut-dt);u32 h=hidKeysHeld(),kd=hidKeysDown();touchPosition tp;hidTouchRead(&tp);bool tz=tp.py>168&&tp.py<200;static bool tY;if(kd&KEY_TOUCH)tY=tz&&tp.px>196&&tp.px<252;if(!(h&KEY_TOUCH))tY=false;
	if(((kd&KEY_X)||((kd&KEY_TOUCH)&&tz&&tp.px>=252))&&!Sa.cache){lampeN=!lampeN;sonT(S_TIC,.7f,lampeN?1.4f:.9f);tuto=fminf(tuto,3);}
	if(scene==RECEP){Et.act=0;return false;}
	if(Et.scn){if(scareMaj(dt))return true;}else{guette(dt);if(etat!=JEU)return true;Et.odeur+=clampf(clampf(1.15f-dVide()/11.5f,0,1)-Et.odeur,-dt*.7f,dt*.9f);
		Ch.niv+=clampf((q<.3f?0:q<1.25f?.10f:q<2.3f?.40f:1)-Ch.niv,-dt*2.5f,dt*4);if((Ch.pas-=dt)<0){Ch.pas=.3f;float r=q<1.25f?0:q<2.3f?2.6f:12;if(r>5&&dVide()<r)bruitT=1.2f;if(r>0)bruitA(n->x,n->z,r);}
		if(!micBuf)micDebut();micLit();Ch.mic=fmaxf(0,Ch.mic-dt);if(Ch.mic<=0&&micNiv>seuilM()){Ch.mic=2.5f;bruitT=1.2f;entendu=true;J("bruit du joueur %.3f",micNiv);if(Sa.cache){if(dVide()<6)Et.sait=true;else bruitA(Sa.sx,Sa.sz,60);}else bruitA(n->x,n->z,60);}}
	if(Sa.cache){Et.cam=clampf(Et.cam+E.cam*dt*1.1f,-.42f,.42f);if(!Et.scn){if(E.oeil&&Et.saut<=0){int k=armoireVers(Et.arm);if(k>=0){J("saut armoire %d -> %d",Et.arm,k);son(S_SAUT,.8f);Et.flash=1;Et.saut=3;Et.sait=Et.mode=false;entreArm(k);}return false;}
			if(E.ok){Sa.cache=false;Et.sait=false;n->x=Sa.sx;n->z=Sa.sz;n->a=chS(Et.arm)>0?-PI/2:PI/2;n->tourne=false;derriere();son(S_ARMOIRE,.5f);E.ok=false;}}return false;}
	// le saut : Y maintenu pour viser, relâché pour partir. Les murs ne comptent pas
	bool y=(h&KEY_Y)||tY;
#ifdef AUTOTEST
	static float ry;if(E.oeil)ry=.8f;y=(ry-=dt)>0;
#endif
	if(y&&Et.saut<=0){Et.vise=true;float c=sinf(camA),e=cosf(camA);Et.vok=false;for(float l=5.2f;l>1;l-=.2f){float X=n->x+c*l,Z=n->z+e*l;if(libre(X,Z)&&(!Et.scn||chDe(X,Z)==cible)){Et.vx=X;Et.vz=Z;Et.vok=true;break;}}}
	else if(Et.vise){Et.vise=false;if(Et.vok&&Et.saut<=0){J("saut %.1f %.1f -> %.1f %.1f",n->x,n->z,Et.vx,Et.vz);son(S_SAUT,.8f);Et.flash=1;Et.saut=2.6f;n->x=Et.vx;n->z=Et.vz;n->vx=n->vz=0;tuto=0;bruitA(n->x,n->z,4.5f);if(!ligneEt(ac[VIDE].x,ac[VIDE].z,n->x,n->z)){Et.vu*=.4f;Et.perd=1;}}}
	float a,b;int k=chL(n->x,n->z,&a,&b);Et.act=0;if(a>.3f){if(hypotf(a-2.6f,b-1.4f)<.95f){Et.act=2;Et.k=k;}}else if(!Et.scn)for(int i=0;i<8;i++){float X,Z;chW(i,-.3f,-1.5f,&X,&Z);Z+=chS(i)*.87f;if(hypotf(n->x-X,n->z-Z)<.80f){Et.act=1;Et.k=i;}}
	Et.fou=false;if(Et.niv<3&&a>.24f&&chDe(n->x,n->z)==k){if(Et.k!=k||Et.dans<=0)Et.dans=0;Et.dans+=dt;Et.k=k;if(Et.dans>.8f&&!(vus>>(9+k)&1)){vus|=1<<(9+k);J("chambre %d vue",k);}if(!(vus>>18&1)&&(Et.niv==1?hypotf(a-3.45f,b-1.15f)<.62f:k==cible&&hypotf(a-1.0f,b-.95f)<.62f)){Et.fou=true;if(Et.act==2){if(hypotf(a-3.45f,b-1.15f)<hypotf(a-2.6f,b-1.4f))Et.act=0;else Et.fou=false;}}}else Et.dans=0;
	if(Et.scn==1&&a<.6f){float X,Z;chW(cible,.6f,-1.5f,&X,&Z);n->x=X;n->vx=0;}      // il est dans le couloir : on ne sort pas
	return false;}
static void npcs(void){met(ELIOR,-3.25f,8,-PI/2);ac[ELIOR].tourne=true;ac[ELIOR].ta=-PI/2;met(NIKO,-2.9f,13.2f,.5f);met(BLUE,-2.5f,14.2f,2.6f);ac[NIKO].cible=BLUE;ac[BLUE].cible=NIKO;met(CINQ,2.6f,12.6f,PI);ac[CINQ].tourne=true;ac[CINQ].ta=-2.4f;}
static void campe(void){met(ELIOR,-1.9f,3.3f,.9f);met(ANGEL,-1.35f,4.25f,.5f);met(CINQ,1.9f,3.1f,-.6f);}
static void finNef(void){ac[NIKO].a=PI/2;libreH();rep_.x=-1.5f;rep_.z=1.2f;placeV();W.pause=0;ac[NIKO].x=-1.5f;ac[NIKO].z=1.2f;ac[BLUE].x=-.9f;ac[BLUE].z=.8f;sauve(false);tuto=0;}
static void finFuite(void){libreH();placeV();tuto=12;Ch.mic=4;sauve(false);}
static void finHall(void){libreH();ac[NIKO].cible=ac[CINQ].cible=-1;static const float Q[4][4]={{ELIOR,3.05f,6.6f,0},{ANGEL,1.3f,10.7f,-.6f},{CINQ,3.3f,1.7f,-1.2f},{NIKO,-1.7f,4.6f,.9f}};for(int i=0;i<4;i++){int k=Q[i][0];if(ac[k].la&&fabsf(ac[k].x-Q[i][1])<.1f)continue;met(k,Q[i][1],Q[i][2],Q[i][3]);ac[k].tourne=true;ac[k].ta=Q[i][3];}Sa.force=0;sauve(false);tuto=0;}
static void groupe(void){met(BLUE,-.75f,1.7f,0);met(ANGEL,.7f,1.35f,0);met(ELIOR,-1.5f,1.35f,0);met(CINQ,1.5f,1.0f,0);}
static void finDort(void){libreH();groupe();for(int i=BLUE;i<=ANGEL;i++)ac[i].tend=2;ac[H].x=0;ac[H].z=24.6f;ac[H].a=PI;derriere();sourd=true;Sa.force=0;rep_.x=0;rep_.z=24.6f;sauve(false);}
static void finSous(void){libreH();ac[H].x=rep_.x=0;ac[H].z=rep_.z=1.7f;ac[H].a=0;derriere();placeV();Ch.mic=3;tuto=8;sauve(false);}
static void finExamDeb(void){libreH();ac[H].x=rep_.x=-1.9f;ac[H].z=rep_.z=1.6f;ac[H].a=1.2f;derriere();sauve(false);}
static void finAveugle(void){libreH();Sa.nuit=true;Sa.nuitK=1;lampeN=false;ac[H].x=rep_.x=-4.9f;ac[H].z=rep_.z=7.3f;ac[H].a=PI/2;ac[NIKO].la=false;derriere();placeV();Ch.mic=3;tuto=0;sauve(false);}
static void finNiko2(void);
static void finLits(void){libreH();ac[H].x=rep_.x=0;ac[H].z=rep_.z=3.f;ac[H].a=0;derriere();placeV();Sa.force=0;Sa.parle=true;Sa.mt=11;tuto=9;Ch.mic=3;sauve(false);}
static void finRecep(void){libreH();static const float Q[4][4]={{ANGEL,1.3f,10.4f,2.6f},{NIKO,4.6f,2.6f,.9f},{BLUE,5.2f,3.4f,PI/2},{CINQ,-2.6f,10.1f,-2.2f}};for(int i=0;i<4;i++){int k=Q[i][0];met(k,Q[i][1],Q[i][2],Q[i][3]);ac[k].tourne=true;ac[k].ta=Q[i][3];}ac[H].x=rep_.x;ac[H].z=rep_.z;ac[H].a=0;derriere();sauve(false);tuto=9;}
static void installe(int e){etape=e;memset(&Sa,0,sizeof Sa);{int v=Et.vues;memset(&Et,0,sizeof Et);if(e==H_CLE)Et.vues=v;}Et.niv=e==H_ET1?1:e==H_ET2?2:3;cible=e==H_ET1?2+(chiffre(2)*5+chiffre(0))%6:e==H_ET2?2+(chiffre(0)*3+chiffre(1))%6:2+chiffre(1)%4;souvP=-1;lieuxCle();lampeQ=NIKO;memset(ac,0,sizeof ac);snprintf(plan,16,"auto");W.on=false;porte=0;lampeN=suit=oeil=noir=false;ecoute=ecouteB=0;porteA=porteB=0;prises+=0;ouverte=e==F_CHAPELLE||e==V_FUITE;barr=ouverte;gres=clarte=clarteB=0;oreilles=e>=V_FUITE;yeux=e>=S_AVEUGLE;sourd=e==V_FUITE;cordeL=e>=C_CORDE;micFin();memset(&Ch,0,sizeof Ch);memset(&C,0,sizeof C);
	scene=e==H_REC?RECEP:e==H_ETAGE||e==H_CLE||e==H_ET1||e==H_ET2?ETAGE:e<=E_COULOIR?MAISON:e==E_FINI?ENTREE:e>=C_NEF&&e<=C_CORDE?CHAPELLE:e==S_AVEUGLE?HALL:e==S_EXAM?EXAM:e==S_SOUS?SOUS:e>=S_NIKO?DORT:e>=S_HALL?HALL:FORET;H=e==S_NIKO||(scene>=FORET&&scene<HALL)?NIKO:scene>=RECEP?ELIOR:scene>=HALL?BLUE:ANGEL;charge(scene<HALL?1:scene<RECEP?2:3);noeuds(scene==ETAGE?4:scene==DORT?1:scene==SOUS?2:e==S_AVEUGLE?3:0);lumi=lumiB=e==E_TABLE?1:0;noirF=1.3f;va(JEU);J("installe etape %d scene %d",e,scene);
	if(e==E_TABLE){nAss=0;met(ANGEL,.3f,6.4f,0);npcs();dlg("debut",finDebut);return;}
	if(scene==MAISON){nAss=5;static const float P[4][3]={{-2.6f,13.7f,PI},{-2.1f,14.4f,PI},{1.75f,12.6f,PI},{0,16.6f,PI}};static const int Q[4]={NIKO,BLUE,ELIOR,CINQ};for(int i=0;i<4;i++)met(Q[i],P[i][0],P[i][1],P[i][2]);met(ANGEL,0,11.9f,PI);met(VIDE,0,1.25f,PI);if(e==E_COULOIR)trajet(R0,7,1,false);derriere();return;}
	if(scene==ENTREE){met(ANGEL,.3f,2.2f,PI);dlg("entree",finEntree);return;}
	if(scene==RECEP){Sa.force=2;lampeN=true;lampeQ=ELIOR;met(ELIOR,0,2.6f,0);rep_.x=0;rep_.z=2.6f;Et.asc=Et.ascB=vus>>7&1;Et.ferme=vus>>7&1;if(!(vus&1)){vus|=1;dlg("recep",finRecep);return;}finRecep();return;}
	if(scene==ETAGE){Sa.force=2;lampeN=false;lampeQ=ELIOR;micDebut();met(ELIOR,0,1.6f,0);if(e==H_CLE){finEtage();return;}if(!(vus>>17&1)){vus|=1<<17;dlg(Et.niv==1?"et1":Et.niv==2?"et2":"etage",finEtage);return;}
		if(Et.niv==3&&vus>>18&1){finEtage();float x,z;chW(cible,2.6f,-1.6f,&x,&z);ac[H].x=rep_.x=x;ac[H].z=rep_.z=z;scareDebut();derriere();return;}finEtage();return;}
	if(scene==SOUS){memset(&Gr,0,sizeof Gr);lampeN=true;lampeQ=BLUE;Sa.force=2;micDebut();met(BLUE,0,1.4f,0);if(!(vus2&1)){vus2|=1;met(VIDE,3,14.2f,PI);dlg("sous",finSous);return;}finSous();return;}
	if(scene==EXAM){lampeN=true;lampeQ=BLUE;Sa.force=2;Sa.silF=3;met(BLUE,-2.1f,1.6f,PI/2);if(!(vus2&16)){vus2|=16;dlg("exam",finExamDeb);return;}finExamDeb();return;}
	if(e==S_AVEUGLE){Sa.force=2;Sa.nv=1;micDebut();met(BLUE,-4.9f,7.3f,PI/2);Sa.nuit=true;Sa.nuitK=1;if(!(vus2&32)){vus2|=32;dlg("aveugle",finAveugle);return;}finAveugle();return;}
	if(scene==HALL){lampeN=true;lampeQ=BLUE;rep_.x=0;rep_.z=2.4f;met(BLUE,0,2.4f,0);if(!(vus&(1<<18))){vus|=1<<18;met(NIKO,-.8f,1.9f,0);met(ANGEL,.8f,2.0f,0);met(ELIOR,1.6f,1.6f,0);met(CINQ,-1.6f,1.6f,0);lampeQ=NIKO;dlg("hall",finHall);return;}Sa.parle=true;finHall();derriere();return;}
	if(e==S_NIKO){lampeN=true;Sa.parle=true;met(NIKO,.2f,2.3f,0);groupe();if(!(vus&(1<<28))){vus|=1<<28;sourd=false;Sa.force=1;dlg("dortoir",finDort);return;}finDort();return;}
	if(e==S_LITS){lampeN=true;lampeQ=BLUE;Sa.parle=true;micDebut();met(BLUE,0,3.f,0);rep_.x=0;rep_.z=3.f;met(VIDE,.15f,19,0);if(!(vus&(1<<29))){vus|=1<<29;Sa.force=1;dlg("lits",finLits);return;}finLits();return;}
	if(scene==CHAPELLE){lampeN=suit=true;rep_.x=-1.5f;rep_.z=1.2f;met(NIKO,-1.5f,1.2f,PI/2);met(BLUE,-.9f,.8f,0);placeV();if(e==C_NEF&&!(vus&65536)){vus|=65536;W.on=false;met(VIDE,0,3.2f,0);dlg("nef",finNef);return;}derriere();return;}
	if(e==V_FUITE){micDebut();Ch.mic=3;campe();lampeN=suit=true;sonne|=3;rep_.x=12;rep_.z=47.4f;met(NIKO,12,47.4f,PI);met(BLUE,11.2f,46.9f,PI);placeV();if(!(vus&131072)){vus|=131072;huile[0]=huile[1]=2;W.on=false;dlg("fuite",finFuite);return;}derriere();return;}
	campe();met(NIKO,.35f,1.6f,0);met(BLUE,-.45f,1.7f,0);if(e==F_DEP){dlg("foret",finForet);return;}
	suit=lampeN=true;if(e==F_PORTE)porte=5;met(VIDE,-2,38,0);if(ouverte){met(VIDE,0,14,0);trajet(R2,6,1,true);}else trajet(R1,8,5,false);}
static void reprend(void){vus=sv.vus;sonne=sv.sonne&255;vus2=sv.sonne>>8;huile[0]=sv.huile[0]&255;huile[1]=sv.huile[1]&255;souv=sv.huile[0]>>8;zmax_=sv.huile[1]>>8;prises=sv.prises;tJeu=sv.t;micSeuil=sv.seuil;strcpy(nomC,sv.nom);bool dep=sv.etape==F_DEP;if(sv.fini){if(sv.etape==E_FIN3||sv.etape==E_FIN4)zone3();else if(sv.etape==E_FIN1){etape=S_HALL;sourd=false;va(TITRE);noir=true;}else installe(sv.etape==E_FIN2?S_SOUS:C_NEF);return;}      // partie finie avec une ancienne démo : on enchaîne
	float X=sv.x,Z=sv.z;installe(dep?F_BATTANT:sv.etape);if(dep){etape=F_DEP;W.on=false;ac[VIDE].la=false;}
	bool pos=scene<=HALL?etape!=S_AVEUGLE:scene==SOUS||scene==RECEP||(scene==ETAGE&&!Et.scn);if(pos){ac[H].x=rep_.x=X;ac[H].z=rep_.z=Z;}rep_.etape=etape;if(scene==SOUS||scene==ETAGE){placeV();derriere();sauve(false);}if(suit){ac[BLUE].x=X-.6f;ac[BLUE].z=Z-.7f;}if(scene>=HALL)return;if(scene==CHAPELLE||etape==V_FUITE)placeV();else if(scene==FORET&&!ouverte&&Z>25&&W.on){met(VIDE,-12,28.6f,0);trajet(R1,8,7,false);}W.pause=fmaxf(W.pause,3);derriere();}
static bool peutCont(void){return svOK&&(!sv.fini||sv.etape==E_FINI||sv.etape==E_FIN1||sv.etape==E_FIN2||sv.etape==E_FIN3||sv.etape==E_FIN4);}
static int zmaxS(void){int a=svOK?sv.huile[1]>>8:0,b=svOK?zoneDe(sv.etape):0;return a>b?a:b;}
static int lues;static void neuf(void){souv=0;zmax_=svOK?zmaxS():0;entendu=false;lues=0;vus=vus2=sonne=prises=0;huile[0]=huile[1]=2;tJeu=0;}
static void finPorte2(void){vus|=128;libreH();}static void finPorte0(void){vus|=64;libreH();}
static void finChapelle(void){installe(C_NEF);}
static void finMelodie(void){etape=C_CARILLON;vus|=2048;libreH();rep_.x=-3.3f;rep_.z=15.1f;sauve(false);}
static void finVol(void){installe(V_FUITE);}
static void finRetour(void){etape=S_HALL;noir=true;sourd=false;va(TITRE);}      // le son revient : on ne joue plus Niko
static void finNiko2(void){installe(S_LITS);}
static void finDortoir(void){installe(S_NIKO);}
static void finCle(void){etape=S_CLE;libreH();rep_.x=ac[H].x;rep_.z=ac[H].z;Sa.force=0;sauve(false);}
static void finFic(void){libreH();Sa.force=0;}
static void finPlaque(void){libreH();ac[H].a=-PI/2;derriere();}
static void zone3(void){vus=0;etape=H_REC;sourd=false;noir=true;va(TITRE);}
static void finMains(void){zone3();}
static void commence(int z){int q=sv.huile[0]>>8;neuf();souv=q;micSeuil=sv.seuil;strcpy(nomC,sv.nom);J("zone choisie %d",z);if(!z){va(NOIR);return;}if(z==3){zone3();return;}sonne=z>1?3:0;etape=z==1?F_DEP:S_HALL;sourd=false;noir=true;va(TITRE);}      // rejouer une zone : on garde les choses trouvées
static void finSonn(void){Et.ascB=1;libreH();sauve(false);}
static void finCab(void){ac[H].x=-2;ac[H].z=11.6f;libreH();sauve(false);}
static void finMonte(void){vus&=511;passeVers(H_ET1,false);}
static void finMonte2(void){vus&=511;passeVers(etape==H_ET1?H_ET2:H_ETAGE,true);}
static void finFou(void){libreH();rep_.x=ac[H].x;rep_.z=ac[H].z;rep_.etape=etape;Et.fige=false;Et.mode=Et.sait=false;Et.vu=0;W.on=true;met(VIDE,0,etape==H_ET1&&rep_.z>9?1.8f:rep_.z<17?31:3,rep_.z<17&&etape!=H_ET1?PI:0);Ch.but=Ch.vite=false;Ch.calc=0;W.pause=2;if(etape==H_ET2)bruitA(ac[H].x,ac[H].z,60);sauve(false);}
static void finTiroir(void){libreH();}
static int souvG;static void finSouv2(void){libreH();}static void finSouv(void){char b[10];if(nSouv(0,NSOUV)==NSOUV){dlg("memo3",finSouv2);return;}if(nSouv(souvG*6,souvG*6+6)==6){snprintf(b,10,"memo%d",souvG);dlg(b,finSouv2);return;}libreH();}
static void prendSouv(int i){souv|=1<<i;souvG=i/6;son(S_BIP,.6f);char b[10];snprintf(b,10,"chose%d",i);J("chose %d prise",i);if(!memcmp(sv.m,"ALS1",4)&&svOK){sv.huile[0]=(sv.huile[0]&255)|souv<<8;ecritFond();}dlg(b,finSouv);}
static void finLift0(void){Et.vues|=256;libreH();}
static void finLit(void){installe(S_SOUS);}
static void finGrille(void){installe(S_EXAM);}
static void finExam(void){vus2|=2;libreH();ac[H].x=rep_.x=0;ac[H].z=rep_.z=3.65f;ac[H].a=PI;derriere();lampeN=true;sauve(false);tuto=0;}
static void finVue(void){installe(S_AVEUGLE);}
static void finMain1(void){if(Mn.q<2)mainDebut();else dlg("main3",finMains);}
static void finTabl(void){libreH();}
static void finSortie2(void){mainDebut();}
static int lues;                                                  // les plaques déjà lues
static void agit(int k){Acteur*n=&ac[H];n->vx=n->vz=0;n->tourne=true;n->ta=atan2f(iX[k]-n->x,iZ[k]-n->z);son(S_BIP,.7f);J("agit %d",k);
	if(k==A_LIT&&Sa.act)n->ta=n->x<0?-PI/2:PI/2;
	if(k==T_DYN&&Et.act==1)n->ta=chS(Et.k)*PI/2;
	switch(k){case K_ASS:porte=1;son(S_VAISSELLE,.6f);n->tourne=false;break;case K_TABLE:posee();break;
	case K_ELIOR:vus|=1;dlg("elior",finParle);break;case K_DUO:vus|=2;dlg("duo",finParle);break;case K_CINQ:vus|=4;dlg("cinq",finParle);break;
	case K_ENTREE:W.on=false;passeVers(E_FINI,true);break;
	case I_VEIL1:case I_VEIL2:{int i=k-I_VEIL1;if(!huile[i])break;huile[i]--;flamme[i]=1;rep_.x=iX[k]+(i?.2f:-1.f);rep_.z=iZ[k]+(i?1.f:0);rep_.etape=etape;float x=n->x,z=n->z;n->x=rep_.x;n->z=rep_.z;sauve(false);n->x=x;n->z=z;son(S_CLOCHE,.35f);n->tourne=false;}break;
	case I_P0:dlg("porte0",finPorte0);break;case I_P2:dlg("porte2",finPorte2);break;case I_P1:if(etape==F_SERRURE)crochete();else dlg("porte1",finP1);break;
	case I_A0:case I_A1:case I_A2:{char b[12];snprintf(b,12,"ardoise%d",k-I_A0);dlg(b,finVu);}break;
	case I_PUITS:vus|=32;dlg("puits",finVu);break;case I_PORTE:vus|=512;dlg("porteseule",finVu);break;case I_CAMP:vus|=8;dlg("camp",finVu);break;case I_CAMP2:vus|=16;dlg("camp2",finVu);break;
	case I_CLOCHE:if(etape==F_PORTE)dlg("accroche",tireDebut);else{vus|=256;dlg("clochevide",finVu);}break;
	case N_PORTE:dlg("melodie",finMelodie);break;case N_CARILLON:if(etape==C_CARILLON)carDebut();else{vus|=2048;dlg("carillonvide",finVu);}break;case N_CORDE:tireChapelle();break;
	case N_ARD1:vus|=4096;dlg("nef1",finVu);break;case N_ARD2:vus|=8192;dlg("nef2",finVu);break;case N_BANC:vus|=16384;dlg("banc",finVu);break;case N_SORTIE:vus|=32768;dlg("sortie",finVu);break;
	case A_ELIOR:vus|=1<<24;dlg("registre",finVu);break;case A_ANGEL:vus|=1<<25;dlg("angelporte",finVu);break;case A_CINQ:vus|=1<<26;dlg("cinqhall",finVu);break;case A_NIKO:vus|=1<<27;dlg("nikohall",finVu);break;
	case A_FIC:case A_FIC1:case A_FIC2:case A_FIC3:case A_FIC4:{bool prem=!(vus>>19&31);vus|=1<<(19+k-A_FIC);if(k==A_FIC2){son(S_OUVRE,.7f);dlg("cle",finCle);}else{son(S_GRINCE,1);dlg(prem?"fichier":"fichier2",finFic);}}break;
	case B_TAB:case B_TAB1:case B_TAB2:vus2|=1<<(8+k-B_TAB);dlg(k==B_TAB?"tab0":k==B_TAB1?"tab1":"tab2",finTabl);break;case B_GRILLE:grilleDebut();break;case B_ESC:vus2|=4;dlg("escalier",finVu);break;
	case X_DRAP:vus2|=8;dlg("drap",finVu);break;case X_LAMPE:vus2|=128;dlg("lampexam",finVu);break;case X_CHAISE:n->x=0;n->z=3;n->ta=0;dlg("chaise",lettresDebut);break;
	case R_ANGEL:vus|=2;dlg("rangel",finVu);break;case R_NIKO:vus|=4;dlg("rniko",finVu);break;case R_BLUE:vus|=8;dlg("rblue",finVu);break;case R_CINQ:vus|=16;dlg("rcinq",finVu);break;case R_CLES:vus|=32;dlg("rcles",finVu);break;case R_REG:vus|=64;dlg("rreg",finVu);break;case R_DISQ:vus|=512;dlg("rdisq",finVu);break;
	case R_SONN:vus|=128;dlg("rsonn",finSonn);break;case R_ASC:if(!(vus&128))dlg("rascf",finVu);else{vus|=256;dlg("rasc",finCab);}break;case R_ESC:if(vus&256)dlg("rmonte",finMonte);else dlg("resc",finVu);break;
	case G_SOUV:prendSouv(souvP);break;
	case T_FOU:chNum=Et.k;if(Et.k==cible){vus|=1<<18;Et.fou=false;W.on=false;dlg(Et.niv==1?"et1cle":"et2cle",finFou);}else{char b[10];snprintf(b,10,"tiroir%d",Et.k%4);sonT(S_ARMOIRE,.7f,1.4f);bruitT=1.2f;bruitA(n->x,n->z,9);dlg(b,finTiroir);}break;
	case T_DYN:if(Et.act==1&&Et.niv<3){chNum=Et.k;dlg(Et.niv==1?Et.k&1?"porteA":"porteB":Et.k&1?"porteC":"porteD",finCarte);}else if(Et.act==1){chNum=Et.k;char b[10];snprintf(b,10,"carte%d",(Et.k-cible+8)&7);vus|=1<<(9+Et.k);dlg(b,finCarte);}else{son(S_ARMOIRE,.6f);bool vu=Et.mode&&Et.perd<1.f;entreArm(Et.k);Et.sait=vu;tuto=0;if(vu)J("il t'a vu entrer");else if(!Et.scn&&!Et.mode&&!(Et.vues>>Et.k&1)){Et.vues|=1<<Et.k;rep_.x=Sa.sx;rep_.z=Sa.sz;float x=n->x,z=n->z;n->x=Sa.sx;n->z=Sa.sz;sauve(false);n->x=x;n->z=z;}}break;
	case T_CLE:dlg("tcle",finCleA);break;case T_ESC:if(Et.niv<3&&vus>>18&1){W.on=false;micFin();dlg(Et.niv==1?"monte1":"monte2",finMonte2);break;}Et.vues|=512;dlg(Et.niv==1?"grille1":Et.niv==2?"grille2":"tesc",finVu);break;case T_LIFT:if(etape==H_CLE){W.on=false;micFin();dlg("tlift",finHotel);}else dlg(Et.niv<3?"tliftm":"tliftf",finLift0);break;
	case A_EXAM:vus|=1<<30;dlg("examen",finVu);break;case A_PORTE:if(etape==S_CLE){son(S_OUVRE,.8f);passeVers(S_NIKO,true);}else dlg("verrou",finVu);break;
	case A_LIT:if(Sa.act==3)pousDebut();else if(Sa.act==2){Sa.cache=true;Sa.sx=n->x;Sa.sz=n->z;Sa.cam=0;n->x=litX(Sa.lit);n->z=litZ(Sa.lit);n->tourne=false;son(S_FEUILLES,.35f);tuto=0;}
		else{lues|=1<<Sa.lit;if(Sa.lit==LB)dlg("plaqueB",finPlaque);else if(LITS[Sa.lit]=='V')dlg("plaqueV",finPlaque);else{char b[12];static int q;snprintf(b,12,"plaque%d",q++%5);dlg(b,finPlaque);}}break;
	case I_GRILLE:W.on=false;ac[VIDE].la=false;suit=false;dlg("chapelle",finChapelle);break;}}
static bool libreN(float x,float z){const Acteur*n=&ac[H];if(!libre(x,z))return scene==FORET&&!libre(n->x,n->z)&&ecart(x,z)<ecart(n->x,n->z);for(int i=0;i<=CINQ;i++)if(i!=H&&ac[i].la&&!(i==BLUE&&suit)){float d=hypotf(x-ac[i].x,z-ac[i].z);if(d<.48f&&d<hypotf(n->x-ac[i].x,n->z-ac[i].z))return false;}return true;}


static void entrees(void){hidScanInput();circlePosition c,cs={0,0};hidCircleRead(&c);irrstCstickRead(&cs);u32 k=hidKeysDown(),h=hidKeysHeld();memset(&E,0,sizeof E);
	float x=abs(c.dx)>22?c.dx/150.f:0,y=abs(c.dy)>22?c.dy/150.f:0;if(h&KEY_DLEFT)x=-1;if(h&KEY_DRIGHT)x=1;if(h&KEY_DUP)y=1;if(h&KEY_DDOWN)y=-1;float n=hypotf(x,y);if(n>1){x/=n;y/=n;}
	float s=sinf(camA),q=cosf(camA);E.x=y*s-x*q;E.z=y*q+x*s;
	E.cam=((h&KEY_L)?1:0)-((h&KEY_R)?1:0);if(abs(cs.dx)>25)E.cam=-cs.dx/110.f;if(abs(cs.dy)>25)E.camy=-cs.dy/110.f;
	touchPosition t;hidTouchRead(&t);bool to=t.px>196&&t.py>168&&t.py<200;bool tb=(k&KEY_TOUCH)&&(D.on||(t.px>196&&!(to&&((etape>E_TABLE&&scene==MAISON)||etape==V_FUITE||(scene>=HALL&&H==BLUE)||scene>=RECEP))));E.oeil=(k&KEY_Y)||((k&KEY_TOUCH)&&to);E.ok=(k&KEY_A)||tb;E.court=h&KEY_B;E.pause=k&KEY_START;}
static float tHum=14;
static bool presMur(void){float x=fabsf(ac[H].x),z=ac[H].z;return scene==HALL?x>4.7f||z<1.5f||z>10.7f:scene==DORT?x>3.3f||z<1.35f||z>25.6f:scene==SOUS?x>4.9f||z>18.8f:scene==EXAM?x>1.8f||z>5.3f:false;}
static void murMaj(float dt){                                       // les malades murmurent, puis se taisent tous en même temps
	if(scene<HALL)return;Sa.nuitK+=clampf((Sa.nuit?1:0)-Sa.nuitK,-dt*.8f,dt*.55f);Sa.bras+=clampf((Sa.main?1:0)-Sa.bras,-dt,dt*.7f);Sa.tourn+=clampf((Sa.regard?1:0)-Sa.tourn,-dt,dt*.8f);Sa.echo=fmaxf(0,Sa.echo-dt*1.7f);Sa.cogne=fmaxf(0,Sa.cogne-dt);if(Sa.force){Sa.parle=Sa.force==1;Sa.mt=6;}else if(scene==HALL){Sa.parle=true;Sa.mt=6;}else if(!D.on&&etat!=PRIS&&etat!=PAUSE&&(Sa.mt-=dt)<=0){Sa.parle=!Sa.parle;Sa.mt=Sa.parle?hasard(9,14):hasard(4.2f,6.f);if(!Sa.parle)Sa.grace=.65f;J("murmures %d",Sa.parle);}
	Sa.grace=fmaxf(0,Sa.grace-dt);float b=Sa.parle&&Sa.mt>.7f?1:0;Sa.ma+=clampf(b-Sa.ma,-dt*1.5f,dt*.9f);Sa.resp+=dt*1.7f*Sa.ma;Sa.tete+=clampf(Sa.teteB-Sa.tete,-dt,dt*.7f);Sa.jk+=clampf((Sa.jadis?1:0)-Sa.jk,-dt*2.8f,dt*2.8f);}
static void chercheLit(void){                                       // au pied d'un lit : la plaque ; sur le côté d'un lit vide : se glisser dessous
	Acteur*n=&ac[H];Sa.act=0;if(etape!=S_LITS)return;float x,z;pousP(&x,&z);if((lues>>LB&1)&&hypotf(n->x-x,n->z-z)<.9f){Sa.act=3;Sa.lit=LB;return;}
	int k=floorf((n->z-2.6f)/2.2f+.5f);if(k<0)k=0;if(k>10)k=10;if(fabsf(n->x)<2.45f){int i=k+(n->x>0?11:0);if(fabsf(n->x)>1.0f&&LITS[i]!='.'&&fabsf(n->z-litZ(i))<.62f&&!(lues>>i&1)&&(i!=LB||Sa.u<=0)){Sa.act=1;Sa.lit=i;}return;}
	for(int i=n->x>0?11:0,f=i+11;i<f;i++)if(LITS[i]=='V'&&i!=LB&&fabsf(n->z-litZ(i))<1.35f){Sa.act=2;Sa.lit=i;return;}}
static bool sanaMaj(float dt){Acteur*n=&ac[H];float v2=hypotf(n->vx,n->vz);Sa.mur=H==BLUE&&!Sa.cache&&presMur();
	if(E.oeil&&(Sa.jadis||Sa.mur)){Sa.jadis=!Sa.jadis;tuto=0;son(S_OEIL,Sa.jadis?.8f:.45f);if(Sa.jadis){Sa.nv++;son(S_FOCUS,.4f);n->vx=n->vz=0;if(scene==EXAM&&(vus2&2)&&n->x>1.f&&n->z>4.f){Sa.jadis=false;dlg("vue",finVue);return true;}if(scene==SOUS)for(int i=0;i<3;i++)if(hypotf(n->x-TAB[i][0],n->z-TAB[i][1])<2.6f&&!(vus2>>(4+8+i)&1)){vus2|=1<<(12+i);rep_.x=n->x;rep_.z=n->z;sauve(false);J("chiffre %d : %d",i,chiffre(i));}}J("autrefois %d en %.1f %.1f",Sa.jadis,n->x,n->z);}
	if(etape==S_NIKO){                                              // il ne s'entend pas marcher : tout le dortoir l'entend, sauf lui
		if(!ac[VIDE].la&&n->z<20.4f){met(VIDE,.15f,26.2f,PI);Ch.but=false;W.on=true;W.pause=.2f;J("il sort du fond");}
		if((Ch.pas-=dt)<0&&W.on){Ch.pas=.3f;if(v2>1.25f)bruitA(.15f,n->z-.5f,60);else if(v2>.3f)bruitA(.15f,n->z,2.2f);}
		if(dVide()<6)for(int i=BLUE;i<=ANGEL;i++)ac[i].peur=.4f;
		if(n->z<3.4f){W.on=false;dlg("niko2",finNiko2);return true;}}
	if(etape==S_SOUS||etape==S_AVEUGLE){bool g=scene==SOUS&&surVerre(n->x,n->z);Ch.niv+=clampf((v2<.3f?0:v2<1.25f?g?.35f:.12f:g?1:v2<2.3f?.42f:1)-Ch.niv,-dt*2.5f,dt*4);
		if((Ch.pas-=dt)<0){Ch.pas=.3f;float r=v2<.3f?0:v2<1.25f?g?4:0:g?60:v2<2.3f?3.0f:15;if(g&&v2>.3f){sonT(S_VERRE,v2<1.25f?.18f:.95f,hasard(.55f,.8f));if(r>5)bruitT=1.2f;}else if(r>5&&dVide()<r)bruitT=1.2f;if(r>0)bruitA(n->x,n->z,r);}
		if(!micBuf)micDebut();micLit();Ch.mic=fmaxf(0,Ch.mic-dt);if(Ch.mic<=0&&micNiv>seuilM()){Ch.mic=2.5f;bruitT=1.2f;entendu=true;J("bruit du joueur %.3f",micNiv);bruitA(n->x,n->z,60);}
		if(etape==S_AVEUGLE&&n->z<1.75f&&fabsf(n->x)<1.05f){W.on=false;micFin();Mn.q=0;dlg("main1",finSortie2);return true;}}
	if(etape==S_LITS){Ch.niv+=clampf((v2<.3f?0:v2<1.25f?.12f:v2<2.3f?.42f:1)-Ch.niv,-dt*2.5f,dt*4);
		if((Ch.pas-=dt)<0){Ch.pas=.3f;float r=Sa.parle?(v2>2.3f?6:0):Sa.grace>0||v2<.3f?0:v2<1.25f?4:60;if(r>5&&!Sa.parle)bruitT=1.2f;if(r>0)bruitA(n->x,n->z,r);}
		if(!micBuf)micDebut();micLit();Ch.mic=fmaxf(0,Ch.mic-dt);if(Ch.mic<=0&&micNiv>seuilM()*(Sa.parle?2:1)){Ch.mic=2.5f;bruitT=1.2f;entendu=true;J("bruit du joueur %.3f",micNiv);if(Sa.cache&&dVide()<3.4f){Sa.cache=false;n->x=Sa.sx;n->z=Sa.sz;pris();return true;}bruitA(Sa.cache?Sa.sx:n->x,Sa.cache?Sa.sz:n->z,Sa.parle?12:60);}
		if(Sa.cache&&E.ok){Sa.cache=false;n->x=Sa.sx;n->z=Sa.sz;n->a=n->x<0?-PI/2:PI/2;derriere();son(S_FEUILLES,.3f);E.ok=false;}}
	chercheLit();return false;}
static void majLibre(float dt){
	if(Et.vise){float x=E.x*cosf(camA)-E.z*sinf(camA);camA+=x*dt*1.9f;}
	if(Sa.jadis||Sa.cache||Et.vise)E.x=E.z=0;
	Acteur*n=&ac[H],*b=&ac[BLUE];float nx0=n->x,nz0=n->z;float v=(E.court?3.2f:1.9f)*(oeil?.75f:1)*(H==ANGEL?.95f:1),vx=E.x*v,vz=E.z*v;n->vx=lerp(n->vx,vx,fminf(1,dt*10));n->vz=lerp(n->vz,vz,fminf(1,dt*10));
	if(libreN(n->x+n->vx*dt,n->z))n->x+=n->vx*dt;else n->vx=0;if(libreN(n->x,n->z+n->vz*dt))n->z+=n->vz*dt;else n->vz=0;if(hypotf(n->vx,n->vz)>.3f){n->tourne=false;tuto=fminf(tuto,2.5f);}
	if(suit){float nv=hypotf(n->vx,n->vz),ex=b->x-n->x,ez=b->z-n->z,dn=hypotf(ex,ez)+.01f;static bool sui;static float ox,oz;static int cote=1;
	if(nv>.3f||dn>2.4f||-(ex*sinf(camA)+ez*cosf(camA))>.45f){float fx=sinf(camA),fz=cosf(camA),rx=-fz,rz=fx;if((ex*rx+ez*rz)*cote<-.55f)cote=-cote;bool ok=false;for(int k=0;k<4&&!ok;k++){float c=(k&1)?-cote:cote,l=k<2?.95f:.65f;ox=rx*c*l+fx*.10f;oz=rz*c*l+fz*.10f;ok=libre(n->x+ox,n->z+oz);}if(!ok){ox=-fx*1.0f;oz=-fz*1.0f;}}
	float dx=n->x+ox-b->x,dz=n->z+oz-b->z,d=hypotf(dx,dz)+.01f;if(d>.7f)sui=true;if(d<.18f)sui=false;float w=sui?fminf(3.7f,.7f+d*1.9f):0,bx=dx/d*w,bz=dz/d*w;
	if(dn<.60f){bx+=ex/dn*1.4f;bz+=ez/dn*1.4f;}
	float ux=b->x-ac[VIDE].x,uz=b->z-ac[VIDE].z,du=hypotf(ux,uz)+.01f;if(ac[VIDE].la&&du<1.1f){bx+=ux/du*2.2f;bz+=uz/du*2.2f;}      // Blue s'écarte tout seul
	if(sui){if(!libre(b->x+bx*.2f,b->z)&&fabsf(bz)>.3f)bx=0;else if(!libre(b->x,b->z+bz*.2f)&&fabsf(bx)>.3f)bz=0;}
	b->vx=lerp(b->vx,bx,fminf(1,dt*7));b->vz=lerp(b->vz,bz,fminf(1,dt*7));if(libre(b->x+b->vx*dt,b->z))b->x+=b->vx*dt;else b->vx=0;if(libre(b->x,b->z+b->vz*dt))b->z+=b->vz*dt;else b->vz=0;if(!sui&&hypotf(b->vx,b->vz)<.12f)b->vx=b->vz=0;
	if(dn>7){b->x=n->x+ox;b->z=n->z+oz;}}
	if(etape==E_TABLE&&(tHum-=dt)<0){tHum=30;canC=sonDe(S_COMPTINE,b->x,b->z,.45f);}
	if(scene==MAISON&&etape>E_TABLE&&E.oeil){oeil=!oeil;tuto=0;son(S_OEIL,.8f);if(oeil)son(S_FOCUS,.4f);}
	if(etape==E_APRES&&n->z<7.0f&&fabsf(n->x)<1.6f&&!D.on){met(VIDE,0,1.25f,PI);dlg("couloir",finCouloir);rep_.x=0;rep_.z=11.9f;rep_.etape=E_COULOIR;return;}
	if(etape==F_DEP&&n->z>10.8f){met(VIDE,-5.6f,17.2f,2.f);dlg("croise",finCroise);rep_.etape=F_BATTANT;return;}
	if(etape==V_FUITE){                                              // chaque pas compte, et le micro aussi
		float v2=hypotf(n->vx,n->vz),r=v2<1.25f?0:v2<2.3f?3.4f:14;Ch.niv+=clampf((v2<.3f?0:v2<1.25f?.12f:v2<2.3f?.42f:1)-Ch.niv,-dt*2.5f,dt*4);if((Ch.pas-=dt)<0){Ch.pas=.3f;if(r>0)bruitA(n->x,n->z,r);}
		if(!micBuf)micDebut();micLit();Ch.mic=fmaxf(0,Ch.mic-dt);if(Ch.mic<=0&&micNiv>seuilM()){Ch.mic=2.5f;bruitT=1.2f;entendu=true;J("bruit du joueur %.3f",micNiv);bruitA(n->x,n->z,30);}
		Ch.cail=fmaxf(0,Ch.cail-dt);Ch.rond=fmaxf(0,Ch.rond-dt);if(E.oeil&&Ch.cail<=0){float q=9.5f;for(;q>.6f;q-=.5f)if(libre(n->x+sinf(camA)*q,n->z+cosf(camA)*q))break;Ch.cx=n->x+sinf(camA)*q;Ch.cz=n->z+cosf(camA)*q;Ch.rx=n->x;Ch.rz=n->z;Ch.vol=.8f;Ch.cail=3.5f;tuto=0;}
		if(Ch.vol>0&&(Ch.vol-=dt)<=0){Ch.vol=0;Ch.rond=1;bruitA(Ch.cx,Ch.cz,20);J("pierre %.1f %.1f",Ch.cx,Ch.cz);}
		if(n->z<7.4f&&fabsf(n->x)<4){W.on=false;micFin();dlg("retour",finRetour);return;}}
	if(etape>=F_BATTANT&&etape<=F_CHAPELLE&&!(vus&1024)&&hypotf(n->x+12,n->z-27)<5.8f){vus|=1024;dlg("hameau",finVu);return;}
	if(Sa.nuit&&!Sa.jadis&&(E.x||E.z)&&hypotf(n->vx,n->vz)>.8f&&fabsf(n->x-nx0)+fabsf(n->z-nz0)<.006f&&Sa.cogne<=0){Sa.cogne=.7f;son(S_CHOC,.35f);bruitA(n->x,n->z,3.5f);}      // on se cogne sans voir quoi
	souvP=-1;if(etape!=S_AVEUGLE&&etape!=V_FUITE&&!Sa.jadis){float m=1.2f;for(int i=0;i<NSOUV;i++){float x,z;if(!souvOu(i,&x,&z))continue;float d=hypotf(x-ac[H].x,z-ac[H].z);if(d<m){m=d;souvP=i;}}}
	if(scene>=RECEP){if(hotelMaj(dt))return;}else if(scene>=HALL&&sanaMaj(dt))return;
	float dv=dVide();
	if(W.on){if(dv<.74f&&!Sa.cache){pris();return;}if(H==NIKO&&dv<4.5f)n->peur=fmaxf(n->peur,.3f);if(dv<9&&(tCoeur-=dt)<0){tCoeur=lerp(.62f,1.5f,clampf((dv-1.2f)/7,0,1));son(S_COEUR,lerp(.95f,.25f,clampf(dv/9,0,1)));}}
	inter=0;if(Sa.jadis||Sa.cache||Et.vise)return;iX[A_LIT]=iX[T_DYN]=iX[T_FOU]=n->x;iZ[A_LIT]=iZ[T_DYN]=iZ[T_FOU]=n->z;if(souvP>=0){float x,z;souvOu(souvP,&x,&z);iX[G_SOUV]=x;iZ[G_SOUV]=z;}float m=9;for(int i=0;i<NI;i++)if(dispo(i)){float q=hypotf(n->x-iX[i],n->z-iZ[i]);if(q<iR[i]&&i==G_SOUV)q=-1;if(q<iR[i]&&q<m){m=q;inter=i+1;}}
	if(E.ok&&inter)agit(inter-1);}
static bool est(const char*s){return !strcmp(plan,s);}
static void cadreC(float x,float y,float z,float lx,float ly,float lz){cam.x=x;cam.y=y;cam.z=z;cam.lx=lx;cam.ly=ly;cam.lz=lz;}
static void majCam(float dt){
	Acteur*n=&ac[H];float t=tEtat;
#ifdef VUE
	{int k=(int)(temps/2.5f)%8;static const int Q[8]={ANGEL,ANGEL,ANGEL,CINQ,CINQ,VIDE,VIDE,ANGEL};static const float P[8][5]={{0,1.15f,1.45f,1.35f},{.2f,2.7f,1.2f,.85f},{.3f,-2.7f,1.3f,.85f},{0,1.15f,1.45f,1.35f},{.3f,2.6f,1.2f,.85f},{.2f,3.2f,1.4f,1.1f},{.1f,1.3f,2.0f,1.92f},{.3f,3.0f,1.3f,1.0f}};
	memset(ac,0,sizeof ac);met(Q[k],0,3.4f,0);if(k==7){met(ELIOR,.75f,3.3f,0);met(NIKO,-.8f,3.3f,0);met(CINQ,-1.5f,3.2f,0);met(BLUE,1.5f,3.2f,0);}scene=FORET;H=NIKO;lumi=1;etat=JEU;D.on=true;D.plein=false;cadreC(P[k][0]*2,P[k][2],3.4f+P[k][1],0,P[k][3],3.4f);return;}
#endif
	if(etat==MENU||etat==ZONES||etat==MICRO||etat==NOMME){float a=sinf(temps*.11f);cadreC(-.6f+a*.35f,1.15f,6.6f+t*.0f,.5f+a*.2f,1.75f,14);return;}
	if(etat==PRIS){Acteur*q=&ac[VIDE];float a=atan2f(n->x-q->x,n->z-q->z),k=clampf(t/1.1f,0,1);float y=hTete(H);cadreC(n->x+sinf(a)*(.55f-.2f*k),y+.05f,n->z+cosf(a)*(.55f-.2f*k),q->x,1.55f+.42f*k,q->z);return;}
	if(!D.on&&etat==JEU&&Sa.cache&&scene==ETAGE){float x,z,X,Z,a=Et.cam;chW(Et.arm,2.6f,1.80f,&x,&z);chW(Et.arm,2.6f-sinf(a)*2,1.80f-cosf(a)*2,&X,&Z);float u=Et.scn==2&&!ac[VIDE].n?clampf(Et.t*1.4f,0,1):0;u=u*u*(3-2*u);cadreC(x,lerp(1.52f,1.60f,u),z,lerp(X,ac[VIDE].x,u),lerp(1.46f,1.99f,u),lerp(Z,ac[VIDE].z,u));return;}
	if(!D.on&&etat==JEU&&Sa.cache){float X=litX(Sa.lit),Z=litZ(Sa.lit),q=X<0?1:-1;Sa.cam=clampf(Sa.cam+E.cam*dt*1.6f*1.f,-1.1f,1.1f);cadreC(X+q*.55f,.25f,Z,X+q*(.55f+cosf(Sa.cam)),.33f,Z-q*sinf(Sa.cam));return;}
	if(!D.on&&(etat==JEU||etat==POUSSE)){camA+=E.cam*dt*2.3f;camP=clampf(camP+E.camy*dt*1.2f,-.05f,.6f);float v=hypotf(E.x,E.z);if(!E.cam&&v>.3f){float d=angd(camA,atan2f(E.x,E.z));if(fabsf(d)<2.2f)camA+=d*dt*.9f*v;}
		float cx=n->x,cz=n->z,cy=H==ANGEL?1.36f:1.5f,ep=0,d=scene==FORET?3.0f:3.2f,dm=d;for(float q=.3f;q<=dm;q+=.15f)if(!libreCam(cx-sinf(camA)*q,cz-cosf(camA)*q)){d=fmaxf(.75f,q-.2f);break;}
		if(scene==ETAGE){static float e;float b=0;for(float q=.1f;q<=.55f;q+=.1f){if(!libreCam(cx-cosf(camA)*q-sinf(camA)*camD,cz+sinf(camA)*q-cosf(camA)*camD))break;b=q;}e+=(b-e)*.12f;ep=e;}      // par-dessus l'épaule : sinon il cache le bout du couloir
		camD=d<camD?lerp(camD,d,fminf(1,dt*14)):lerp(camD,d,fminf(1,dt*3));float py=cy+sinf(camP)*camD+(dm-camD)*.12f,qz=cz-cosf(camA)*camD*cosf(camP);py=fmaxf(fminf(py,plafond(qz)-.2f),.6f);
		cadreC(cx-sinf(camA)*camD*cosf(camP)-cosf(camA)*ep,py,qz+sinf(camA)*ep,cx+sinf(camA)*.4f-cosf(camA)*ep,cy,cz+cosf(camA)*.4f+sinf(camA)*ep);if(scene==CHAPELLE){cam.x=clampf(cam.x,-3.95f,3.95f);cam.z=clampf(cam.z,.25f,17.6f);}else if(scene>=HALL){float X=scene==DORT?4.4f:scene==EXAM?2.65f:scene==ETAGE?6:5.8f;cam.x=clampf(cam.x,-X,X);cam.z=clampf(cam.z,.2f,scene==HALL?11.8f:scene==DORT?26.8f:scene==SOUS?19.8f:scene==RECEP?12.8f:scene==ETAGE?32.85f:6.25f);}return;}
	int s=-1;for(int i=0;i<NA;i++)if(est(CLE[i]))s=i;if(est("auto"))s=parleur;
	if(s>=0){Acteur*a=&ac[s];static const float O[13]={.42f,-.42f,.75f,-.75f,1.1f,-1.1f,.1f,1.45f,-1.45f,1.9f,-1.9f,2.4f,-2.4f};float y=hTete(s);static int der=-1;static float dx,dz,da,ra,rr;
		if(der!=s||hypotf(a->x-dx,a->z-dz)>.4f||fabsf(angd(da,a->a))>.5f){der=s;dx=a->x;dz=a->z;da=a->a;float mieux=1e9;ra=a->a;rr=1.1f;
			for(int i=0;i<26;i++){float q=a->a+O[i%13],l=(i<13?1.75f:1.3f)*(TAILLE[s]<.9f?.9f:1),X=a->x+sinf(q)*l,Z=a->z+cosf(q)*l,c=i%13+(i<13?0:2.5f);if(c>=mieux||!libreCam(X,Z))continue;bool ok=true;if(scene>=RECEP)for(int m=1;m<5;m++)ok&=libreCam(a->x+(X-a->x)*m/5,a->z+(Z-a->z)*m/5);for(int k=0;k<NA&&ok;k++)if(k!=s&&ac[k].la)for(int m=0;m<6;m++){float f=.35f+m*.16f;if(hypotf(a->x+(X-a->x)*f-ac[k].x,a->z+(Z-a->z)*f-ac[k].z)<.52f)ok=false;}if(ok){mieux=c;ra=q;rr=l;}}}
		cadreC(a->x+sinf(ra)*rr,y+.02f,a->z+cosf(ra)*rr,a->x,y-.22f,a->z);return;}
	if(est("vue")){cadreC(vue[0],vue[1],vue[2],vue[3],vue[4],vue[5]);return;}}
static void secoue(float dt){if(secousse>0){float k=secousse*.045f*sinf(temps*58);cam.y+=k;cam.ly+=k*.4f;secousse=fmaxf(0,secousse-dt*3.2f);}}
static void v6(float x,float y,float z,float dx,float dy,float dz,float ex,float ey,float ez,int tx,const u8*c){if(dynN+6>DYNMAX)return;Som*s=&dyn[dynB][dynN];dynN+=6;static const s8 U[6][2]={{-1,-1},{1,-1},{1,1},{-1,-1},{1,1},{-1,1}};
	for(int i=0;i<6;i++){float a=U[i][0],b=U[i][1];s[i].p[0]=x+dx*a+ex*b;s[i].p[1]=y+dy*a+ey*b;s[i].p[2]=z+dz*a+ez*b;s[i].t[0]=TUV[tx][0]+TUVL*(a*.5f+.5f);s[i].t[1]=TUV[tx][1]+TUVL*(b*.5f+.5f);s[i].n[0]=0;s[i].n[1]=1;s[i].n[2]=0;memcpy(s[i].c,c,4);}}
static void buf(Som*b){C3D_BufInfo*i=C3D_GetBufInfo();BufInfo_Init(i);BufInfo_Add(i,b,sizeof(Som),4,0x3210);}

// ------------------------------------------------------------------ dessin
static int nOmb,nAlp,nAdd;
static void plat(float x,float z,float a,float l,float p,int tx,const u8*c){float s=sinf(a),q=cosf(a);v6(x,.022f,z,q*l,0,-s*l,s*p,0,q*p,tx,c);}
static void traces(const float(*r)[2],int n){                       // ce que voit l'œil d'Angel : les pas de l'Incomplet
	float w=.82f+.18f*sinf(temps*5);u8 c[4]={255,150,60,215*oeilK*w};int g=0;for(int i=0;i<n-1;i++){float dx=r[i+1][0]-r[i][0],dz=r[i+1][1]-r[i][1],l=hypotf(dx,dz),a=atan2f(dx,dz);dx/=l;dz/=l;for(float q=.2f;q<l;q+=.46f){g^=1;float s=g?.13f:-.13f;plat(r[i][0]+dx*q+dz*s,r[i][1]+dz*q-dx*s,a,.075f,.17f,T_ROND,c);}
		u8 d[4]={255,90,40,120*oeilK};plat(r[i+1][0],r[i+1][1],0,.42f,.42f,T_HALO,d);}}
static void prepDyn(void){dynB^=1;dynN=0;float a=atan2f(cam.lx-cam.x,cam.lz-cam.z),rx=-cosf(a),rz=sinf(a);
	u8 c[4]={4,3,8,150};for(int i=0;i<NA;i++)if(ac[i].la&&!ac[i].assis&&!(Sa.jk>.5f&&i!=H)&&!(Sa.cache&&i==H))v6(ac[i].x,.03f,ac[i].z,.50f,0,0,0,0,.50f,T_HALO,c);
	if(scene==MAISON&&oeilK>.02f)traces(R0,7);nOmb=dynN;
	if(scene==FORET){for(int i=0;i<26;i++){float h=i*7.31f,x=cam.x+fmodf(h*3.7f+temps*.22f-cam.x+4096,26)-13,z=cam.z+fmodf(h*5.3f+temps*.10f-cam.z+4096,26)-13,d=hypotf(x-cam.x,z-cam.z);if(d<2.5f)continue;u8 p[4]={96,112,140,(int)(26*clampf((d-2.5f)/3,0,1)*clampf((13-d)/4,0,1))};v6(x,.45f+.25f*sinf(h),z,rx*2.4f,0,rz*2.4f,0,.75f,0,T_HALO,p);}      // nappes de brume
		u8 k[4]={70,58,44,255};if(hypotf(cam.x-CLX,cam.z-CLZ)<16)v6(CLX-.42f,1.45f-C.corde*.35f,CLZ,rx*.014f,0,rz*.014f,0,.75f,0,T_BLANC,k);}
	if(scene==CHAPELLE){u8 k[4]={70,58,44,255};float b=lerp(3.3f,1.05f,clampf(cordeL,0,1))-C.corde*.35f,q=(4.05f-b)/2;v6(0,b+q,16.5f,rx*.018f,0,rz*.018f,0,q,0,T_BLANC,k);v6(0,b,16.5f,rx*.05f,0,rz*.05f,0,.06f,0,T_BLANC,k);}
	if(etape==V_FUITE&&scene==FORET){if(Ch.vol>0){float u=1-Ch.vol/.8f;u8 k[4]={150,150,160,255};v6(lerp(Ch.rx,Ch.cx,u),1.3f*(1-u)+2.6f*sinf(u*PI),lerp(Ch.rz,Ch.cz,u),rx*.045f,0,rz*.045f,0,.045f,0,T_ROND,k);}
		if(Ch.rond>0){u8 k[4]={200,214,255,(int)(150*Ch.rond)};float r=.3f+(1-Ch.rond)*2.6f;plat(Ch.cx,Ch.cz,0,r,r,T_HALO,k);}}
	if(scene==SOUS&&Sa.jk<.5f)for(int i=0;i<NVER;i++){if(hypotf(VER[i][0]-ac[H].x,VER[i][1]-ac[H].z)>7)continue;for(int k=0;k<15;k++){float h=i*31+k*7.7f,a=h*2.4f,r=VER[i][2]*sqrtf(fmodf(h*.618f,1)),x=VER[i][0]+cosf(a)*r,z=VER[i][1]+sinf(a)*r,e=.7f+.3f*sinf(temps*2+h+camA*3),t=.03f+.035f*fmodf(h*.37f,1);u8 c[4]={(int)(120*e),(int)(150*e),(int)(150*e),200};plat(x,z,h,t,t*.6f,T_BLANC,c);}}      // du verre
	if(scene==SOUS&&Sa.jk>.5f)for(int i=0;i<3;i++){static const u8 SEG[10]={0x3f,0x06,0x5b,0x4f,0x66,0x6d,0x7d,0x07,0x7f,0x6f};static const float P[7][4]={{0,.24f,.12f,.022f},{.12f,.12f,.022f,.12f},{.12f,-.12f,.022f,.12f},{0,-.24f,.12f,.022f},{-.12f,-.12f,.022f,.12f},{-.12f,.12f,.022f,.12f},{0,0,.12f,.022f}};
		float X=TAB[i][0]+TAB[i][2]*.075f,s=TAB[i][2];u8 c[4]={250,250,244,255};int g=SEG[chiffre(i)];for(int k=0;k<7;k++)if(g>>k&1)v6(X,1.46f+P[k][1],TAB[i][1]-s*(.12f+P[k][0]),0,0,-s*P[k][2],0,P[k][3],0,T_BLANC,c);}      // à la craie
	if(scene==DORT){if(Sa.ouvre>0){u8 k[4]={4,5,8,255};v6(0,1.15f,26.90f,.64f,0,0,0,1.14f,0,T_BLANC,k);}
		if(sourd&&W.on){float k=clampf(1.15f-dVide()/8,0,1);for(int i=0;i<46;i++){float h=i*7.31f,q=fmodf(h*1.7f+temps*(.9f+.1f*(i%5)),3.4f),x=fmodf(h*3.1f,8.4f)-4.2f,z=cam.z+sinf(camA)*0+cosf(camA)*(1.2f+fmodf(h*2.3f,8));u8 p[4]={190,196,192,(int)(150*k*(1-q/3.6f))};v6(x+.03f*sinf(temps*31+h),3.5f-q,z,rx*.022f,0,rz*.022f,0,.022f,0,T_ROND,p);}}}      // le plafond s'effrite sous ses pas
	if(scene==ETAGE){int q=chDe(cam.x,cam.z);if(q<0)for(int i=0;i<8;i++){float x,z,X,Z;chW(i,0,-1.5f,&x,&z);if(fabsf(z-cam.z)>7)continue;chW(i,2.25f,-2.51f,&X,&Z);u8 k[4]={30,38,50,255};v6(X,1.25f,Z,.75f,0,0,0,.76f,0,T_BLANC,k);}}      // vus du couloir, les miroirs sont noirs
	if(clarte>.01f){u8 k[4]={225,236,240,(int)(255*clampf(clarte*1.4f,0,1))};v6(0,1.12f,.118f,.50f,0,0,0,1.10f,0,T_BLANC,k);}
	nAlp=dynN-nOmb;
	{float f=.9f+.05f*sinf(temps*9)+.04f*sinf(temps*23);u8 q[4]={255,190,96,0};
		if(scene==MAISON&&lumi>.05f){q[3]=74*lumi;v6(0,2.15f,8.4f,rx*1.0f,0,rz*1.0f,0,.8f,0,T_HALO,q);q[3]=66*f*lumi;v6(0,2.45f,14.2f,rx*1.3f,0,rz*1.3f,0,.8f,0,T_HALO,q);q[3]=60*lumi;v6(-.86f,2.05f,2.7f,rx*.5f,0,rz*.5f,0,.5f,0,T_HALO,q);}
		if(lampeN&&ac[lampeQ].la&&!Sa.cache&&Sa.jk<.5f){const Acteur*l=&ac[lampeQ];float b=l->a;q[3]=90*f;v6(l->x+sinf(b)*.42f-cosf(b)*.25f,.85f,l->z+cosf(b)*.42f+sinf(b)*.25f,rx*.6f,0,rz*.6f,0,.6f,0,T_HALO,q);}
		if(etape!=S_AVEUGLE&&etape!=V_FUITE&&Sa.jk<.5f&&!Sa.cache)for(int i=0;i<NSOUV;i++){float x,z;if(!souvOu(i,&x,&z)||hypotf(x-cam.x,z-cam.z)>13)continue;float b=powf(.5f+.5f*sinf(temps*1.7f+i*2.1f),3);u8 m[4]={214,190,130,(int)(46+150*b)};plat(x,z,0,.34f,.34f,T_HALO,m);v6(x,.10f,z,rx*(.05f+.10f*b),0,rz*(.05f+.10f*b),0,.05f+.10f*b,0,T_HALO,m);m[3]=255*b;v6(x,.10f,z,rx*.16f*b,0,rz*.16f*b,0,.006f,0,T_BLANC,m);v6(x,.10f,z,rx*.006f,0,rz*.006f,0,.16f*b,0,T_BLANC,m);}      // un petit reflet, par moments
		if(Et.vise&&Et.vok){float b=.75f+.25f*sinf(temps*9);u8 m[4]={120,214,170,(int)(170*b)};plat(Et.vx,Et.vz,0,.55f,.55f,T_HALO,m);plat(Et.vx,Et.vz,0,.30f,.30f,T_ROND,m);m[3]=90*b;v6(Et.vx,.9f,Et.vz,rx*.26f,0,rz*.26f,0,.95f,0,T_HALO,m);}
		if(scene>=RECEP&&Et.asc>.02f){u8 m[4]={255,206,120,(int)(90*Et.asc)};v6(scene==RECEP?-2:0,1.3f,scene==RECEP?12.9f:32.9f,1.3f,0,0,0,1.5f,0,T_HALO,m);plat(scene==RECEP?-2:0,scene==RECEP?12.2f:32.2f,0,1.3f,1.2f,T_HALO,m);}
		if(scene==ETAGE){u8 m[4]={255,190,110,70};v6(.0f,2.72f,32.85f,.5f,0,0,0,.25f,0,T_HALO,m);}
		if(scene==FORET)for(int i=0;i<3;i++){float X=i==0?V1X:i==1?V2X:-1.f,Z=i==0?V1Z:i==1?V2Z:3.5f,k=i<2?flamme[i]:1;if(k>.02f){q[3]=95*k*f;v6(X,.18f,Z,rx*.55f,0,rz*.55f,0,.55f,0,T_HALO,q);q[3]=50*k*f;plat(X,Z,0,1.7f,1.7f,T_HALO,q);}}
		if(scene==CHAPELLE)for(int i=0;i<6;i++){int g=i&1;float Z=4.7f+(i/2)*3.6f,X=g?1:-1;u8 m[4]={70,96,170,34};for(int j=0;j<3;j++)plat(X*(3.3f-j*.75f),Z+.12f*j,0,.62f,.55f,T_HALO,m);m[3]=30;v6(X*4.0f,3.05f,Z,0,0,.9f,0,1.6f,0,T_HALO,m);}
		if(etape==S_NIKO&&sourd){u8 m[4]={255,190,96,(int)(105*f*clampf((cam.z-5)/9,0,1))};v6(0,1.1f,1.5f,rx*2.8f,0,rz*2.8f,0,1.7f,0,T_HALO,m);}
		if(scene==HALL&&Sa.jk>.5f){u8 m[4]={255,206,110,(int)(150+60*sinf(temps*4))};v6(FICH[2][0]+.72f,.82f,FICH[2][1],0,0,.32f,0,.32f,0,T_HALO,m);v6(FICH[2][0]+.72f,.82f,FICH[2][1],.32f,0,0,0,.32f,0,T_HALO,m);}
		if(clarte>.01f){u8 m[4]={200,220,235,(int)(120*clarte)};v6(0,1.2f,.25f,2.0f*clarte,0,0,0,1.9f*clarte,0,T_HALO,m);plat(0,1.9f,0,1.7f,2.2f,T_HALO,m);}}
	nAdd=dynN-nOmb-nAlp;}
static void lampe_(float x,float y,float z,float r,float cr,float cg,float cb){C3D_FVUnifSet(GPU_VERTEX_SHADER,uLpos,x,y,z,1/(r*r));C3D_FVUnifSet(GPU_VERTEX_SHADER,uLcol,cr,cg,cb,0);}
static bool cacheB(float d){float hx=ac[H].x-cam.x,hz=ac[H].z-cam.z,l=hypotf(hx,hz)+.01f,bx=ac[BLUE].x-cam.x,bz=ac[BLUE].z-cam.z;return d<1.0f||(d<l-.2f&&fabsf(bx*hz-bz*hx)/l<.55f);}      // Blue ne cache jamais Niko
static void silhouette(float x,float z,float a){                    // autrefois, il était assis là. À chaque regard, sa tête se tourne un peu plus
	Pose p={0};p.bas=-.36f;p.lp[0]=p.lp[1]=1.42f;p.lk[0]=p.lk[1]=1.38f;p.tx=.10f;p.ap[0]=p.ap[1]=.50f;p.ae[0]=p.ae[1]=.70f;p.hz=.2f;p.hy=scene==EXAM?1.35f*Sa.tourn:clampf(angd(a,atan2f(cam.x-x,cam.z-z)),-1.5f,1.5f)*clampf((Sa.nv-1)*.34f,0,1);if(scene==EXAM){p.ap[0]=lerp(.5f,.75f,Sa.bras);p.ar[0]=1.35f*Sa.bras;p.ae[0]=lerp(.7f,.05f,Sa.bras);}C3D_Mtx m=at(x,0,z,a,1);if(scene!=HALL)dess(mChaise,&m);
	m=at(x,0,z,a,TAILLE[VIDE]);bool s=ac[VIDE].assis;ac[VIDE].assis=true;dessPerso(VIDE,&m,&p,0,scene==EXAM?Sa.silF:0);ac[VIDE].assis=s;}
static void teinteH(void){if(Et.niv==1)teinte(1.10f,.98f,.84f,0,0,0);else if(Et.niv==2)teinte(.86f,.94f,1.14f,0,0,0);else teinte(1,1,1,0,0,0);}
static bool souvOu(int i,float*x,float*z){if(SP[i].sc!=scene||(souv>>i&1))return false;if(scene==ETAGE){if(SP[i].k/10!=Et.niv)return false;chW(SP[i].k%10,SP[i].x,SP[i].z,x,z);return true;}*x=SP[i].x;*z=SP[i].z;return true;}
static int chaiseR(int k){return Et.niv!=2?0:k==cible?2:k==(cible+3)%8?3:k==(cible+5)%8?1:0;}      // au deuxième : 1 la chaise est dans la chambre, 2 dans la glace
static void meubleH(int k,bool pers){                                // une chambre et son armoire ; pers : aussi les personnages, pour le reflet
	float x,z,a=chS(k)>0?0:PI;chW(k,0,0,&x,&z);C3D_Mtx c=at(x,0,z,a,1),o,p;dess(mChambre,&c);o=fils(&c,2.6f,0,1.86f,0,0,0);dess(mArm,&o);bool ici=Sa.cache&&Et.arm==k;float v=ici?.05f:.0f;p=fils(&o,-.66f,0,-.02f,0,v,0);dess(mArP[0],&p);p=fils(&o,.66f,0,-.02f,0,-v,0);dess(mArP[1],&p);
	if(chaiseR(k)>>pers&1){p=fils(&c,1.0f,0,.95f,0,2.6f,0);dess(mChaise,&p);}
	if(Et.niv==3&&k==cible){p=fils(&c,3.92f,0,-1.72f,0,PI/2,0);dess(mChariot,&p);if(!(vus>>18&1)){p=fils(&p,-.26f,.785f,.20f,PI/2,.4f,0);teinte(1.3f,1.2f,1,.05f,.04f,.02f);dess(mCleA,&p);teinte(1,1,1,0,0,0);}}
	if(pers)for(int i=0;i<NA;i++){Acteur*q=&ac[i];if(!q->la||(i==H&&Sa.cache)||chDe(q->x,q->z)!=k)continue;bool g=i==H&&Et.fige;c=at(q->x,0,q->z,g?atan2f(cam.x-q->x,2*mirZ-cam.z-q->z):q->a,TAILLE[i]);teinte(1,1,1,0,0,0);dessPerso(i,&c,&q->p,q->voile,i==VIDE?2:g?0:q->peur>0?2:q->clin<0?1:0);teinteH();}}
static void lumH(bool m_){const Acteur*l=&ac[lampeQ];float f=.92f+.05f*sinf(temps*9)+.05f*sinf(temps*23),b=l->a,z=l->z+cosf(b)*.4f;bool cab=D.on&&ac[H].z>32.7f&&scene==ETAGE;
	if(lampeN&&!Sa.cache){lum(.20f,.225f,.27f,.10f);lampe_(l->x+sinf(b)*.4f,1.25f,m_?2*mirZ-z:z,7.2f,1.5f*f,1.12f*f,.74f*f);}else{lum(.32f,.37f,.48f,.15f);lampe_(0,2.3f,33.3f,cab?4:7.5f,.55f,.42f,.24f);if(scene==RECEP)lampe_(-2,2.3f,13,6.5f,.55f*Et.asc,.42f*Et.asc,.24f*Et.asc);}}
static void cabine_(float x,float z){C3D_Mtx c=at(x,0,z+.10f,0,1);if(Et.asc>.01f||D.on)dess(mCabine,&c);c=at(x-1-Et.asc*.97f,0,z+.08f,0,1);dess(mAsP,&c);c=at(x+Et.asc*.97f,0,z+.08f,0,1);dess(mAsP,&c);}
static void hotel(C3D_Mtx m){
	C3D_FVUnifSet(GPU_VERTEX_SHADER,uLdir,-.30f,.86f,-.40f,0);teinte(1,1,1,0,0,0);C3D_FVUnifSet(GPU_VERTEX_SHADER,uFog,5,scene==RECEP?1/22.f:1/24.f,1,0);lumH(false);
	if(scene==RECEP){dess(mRecep,&m);cabine_(-2,13);}
	else{teinteH();int k=chDe(cam.x,cam.z);float av=cosf(atan2f(cam.lx-cam.x,cam.lz-cam.z));bool cab=cam.z>32.9f;
		for(int b=0;b<4;b++){float a=b*8,e=b==3?33:a+8;if(k>=0?(cam.z<a-3||cam.z>e+3):(av>.35f&&e<cam.z-.5f)||(av<-.35f&&a>cam.z+.5f))continue;dess(mEtage[b],&m);}
		if(cam.z>18||cab)cabine_(0,33);
		if(k<0)for(int i=0;i<8;i++){float x,z;chW(i,0,-1.5f,&x,&z);float d=z-cam.z;if(fabsf(d)>8.5f||(av>.5f&&d<-2.6f)||(av<-.5f&&d>2.6f))continue;meubleH(i,false);C3D_Mtx q=at(chS(i)*1.5f,0,z,chS(i)>0?-PI/2:PI/2,1);q=fils(&q,.87f,1.51f,.02f,0,0,0);dess(mChf[Et.niv-1],&q);}
		else{meubleH(k,false);mirZ=CHZ[k>>1]-chS(k)*2.5f;mir=true;cullN();lumH(true);meubleH(k,true);mir=false;cullN();lumH(false);}teinte(1,1,1,0,0,0);}
	float f=.92f+.05f*sinf(temps*9)+.05f*sinf(temps*23);if(lampeN&&!Sa.cache){lum(.27f,.30f,.34f,.16f);C3D_FVUnifSet(GPU_VERTEX_SHADER,uLcol,.62f*f,.48f*f,.32f*f,0);}else lum(.34f,.39f,.50f,.18f);}
static void sana(C3D_Mtx m){
	if(scene>=RECEP){hotel(m);return;}
	bool v=Sa.jk>.5f;const Acteur*l=&ac[lampeQ];float f=.92f+.05f*sinf(temps*9)+.05f*sinf(temps*23),b=l->a;teinte(1,1,1,0,0,0);C3D_FVUnifSet(GPU_VERTEX_SHADER,uLdir,-.30f,.86f,-.40f,0);
	if(v){C3D_FVUnifSet(GPU_VERTEX_SHADER,uFog,8,1/34.f,.85f,0);lum(1,1,1,0);}else if(Sa.nuitK>.02f&&!D.on){C3D_FVUnifSet(GPU_VERTEX_SHADER,uFog,.4f,1/3.f,1,0);lum(.05f,.055f,.07f,.02f);lampe_(ac[H].x,1.f,ac[H].z,1.5f,.20f,.22f,.28f);}else{C3D_FVUnifSet(GPU_VERTEX_SHADER,uFog,4,etape==S_NIKO?1/30.f:1/13.f,1,0);lum(.20f,.235f,.27f,.11f);if(lampeN&&!Sa.cache)lampe_(l->x+sinf(b)*.4f,1.25f,l->z+cosf(b)*.4f,7.4f,1.5f*f,1.12f*f,.74f*f);}
	dess(scene==HALL?mHall[v]:scene==SOUS?mSous[v]:scene==EXAM?mExam[v]:mDort[v],&m);
	if(v)lum(.80f,.79f,.75f,.24f);
	if(scene==HALL){if(v)silhouette(-3.3f,.55f,0);}
	else if(scene==SOUS){if(v)silhouette(4.6f,18.6f,PI);}
	else if(scene==EXAM){C3D_Mtx c=at(1.75f,0,3.4f,PI,1);dess(mLitM[v],&c);
		if(v){C3D_Mtx k=fils(&c,0,.60f,0,0,0,0);Mtx_Scale(&k,1,1+(Sa.mort?0:.12f*sinf(temps*1.7f)),1);dess(mCorps[1],&k);k=fils(&c,-.72f,.76f,0,0,0,0);teinte(1.15f,1.1f,1.05f,0,0,0);dess(mTeteM,&k);teinte(1,1,1,0,0,0);silhouette(1.05f,4.42f,PI);}
		else{C3D_Mtx k=at(1.05f,0,4.42f,PI,1);dess(mChaise,&k);if(!Sa.drape){k=at(0,0,.62f,0,1);teinte(.86f,1.02f,1.28f,.10f,.10f,.11f);dess(mAssis,&k);teinte(1,1,1,0,0,0);}}}
	else{float fx=cam.lx-cam.x,fz=cam.lz-cam.z,d=hypotf(fx,fz)+.001f,bx,bz;fx/=d;fz/=d;litB(&bx,&bz);int ns=0;
		for(int i=0;i<NLIT;i++){char t=LITS[i];float x=litX(i),z=litZ(i);if(v){if(i==LC)t='V';else if(i==LB)t='.';}else if(i==LB){x=bx;z=bz;}if(t=='.')continue;float dx=x-cam.x,dz=z-cam.z,av=dx*fx+dz*fz;if(av<-1.3f||av>(v?26:16.5f)||fabsf(dx*fz-dz*fx)>fmaxf(av,0)*.75f+2.2f)continue;
			C3D_Mtx c=at(x,0,z,i<11?0:PI,1);dess(mLitM[v],&c);if(!v&&t!='P')continue;                   // autrefois, tous les lits étaient occupés
			C3D_Mtx k=fils(&c,0,v?.60f:.56f,0,0,0,0);Mtx_Scale(&k,1,1+.10f*sinf((v?temps*1.7f:Sa.resp)+i*.8f),1);dess(mCorps[v],&k);
			float lz=(ac[H].z-z)*(i<11?1:-1);k=fils(&c,-.72f,.76f,0,(lz>0?1:-1)*1.15f*Sa.tete,0,0);if(v)teinte(1.15f,1.1f,1.05f,0,0,0);dess(mTeteM,&k);teinte(1,1,1,0,0,0);
			if(v&&av<11&&ns<5){ns++;silhouette(x*.86f,z+.88f,PI);}}
		if(!v&&ac[VIDE].la&&ac[VIDE].assis){C3D_Mtx c=at(ac[VIDE].x,0,ac[VIDE].z,ac[VIDE].a,1);dess(mChaise,&c);}}
	if(v)C3D_FVUnifSet(GPU_VERTEX_SHADER,uLcol,0,0,0,0);else if(Sa.nuitK>.02f&&!D.on){lum(.12f,.13f,.17f,.05f);C3D_FVUnifSet(GPU_VERTEX_SHADER,uLcol,0,0,0,0);}else{lum(.27f,.30f,.34f,.16f);C3D_FVUnifSet(GPU_VERTEX_SHADER,uLcol,.62f*f,.48f*f,.32f*f,0);}}
static void monde(void){
	C3D_Mtx m=at(0,0,0,0,1);float vac=.96f+.03f*sinf(temps*9)+.02f*sinf(temps*23),e=lumi;if(gres>0)e*=.25f+.75f*(sinf(temps*43)*sinf(temps*17)>0);
	lampe_(0,0,0,1,0,0,0);C3D_FVUnifSet(GPU_VERTEX_SHADER,uLdir,.42f,.74f,-.52f,0);
	if(scene==MAISON){
		float o=oeilK*.10f,r=lerp(.17f,.98f*vac,e)+o,g=lerp(.20f,.98f*vac,e)+o*.55f,b=lerp(.33f,vac,e)+o*.2f;lum(1,1,1,0);C3D_FVUnifSet(GPU_VERTEX_SHADER,uFog,lerp(3,9,e),1/lerp(15.f,26.f,e),lerp(.92f,.5f,e),0);teinte(r,g,b,0,0,0);dess(mCuisine,&m);
		static const float T[5][2]={{-.46f,13.75f},{.46f,13.75f},{-.46f,14.8f},{.46f,14.8f},{0,15.25f}};
		for(int i=0;i<5;i++){float x=T[i][0],z=T[i][1],a=i==4?PI:x<0?PI/2:-PI/2;if(i<nAss){m=at(x,.787f,z,a,1);dess(mAss,&m);}m=at(x,.787f,z,a,1);dess(mCouv,&m);if(i<4){m=at(x*.56f,.787f,z+(x<0?.17f:-.17f),0,1);dess(mVerre,&m);}}
		if(!nAss&&porte!=1){m=at(-.35f,.92f,8.45f,0,1);dess(mPile,&m);}if(nAss){m=at(0,.787f,14.27f,0,1);dess(mRepas,&m);m=at(.16f,.787f,14.02f,.4f,1);dess(mBout,&m);}
		float z=D.on?cam.lz:ac[H].z;lampe_(0,2.5f,z<5?2.7f:z<11.1f?8.4f:14.2f,z<5?4:6.5f,.42f*e,.32f*e,.20f*e);lum(lerp(.21f,.70f,e)+o,lerp(.235f,.67f,e)+o*.5f,lerp(.37f,.70f,e),lerp(.10f,.22f,e));}
	else if(scene==ENTREE){
		lum(1,1,1,0);C3D_FVUnifSet(GPU_VERTEX_SHADER,uFog,6,1/20.f,.8f,0);teinte(.30f,.33f,.47f,0,0,0);dess(mDedans,&m);dess(mDrap,&m);m=at(-6+.57f,1.66f,4.5f,PI/2,1);Mtx_RotateZ(&m,.16f*sinf(temps*PI),true);dess(mBal,&m);
		if(porteA>.02f){m=at(0,0,0,0,1);lum(.52f,.60f,.86f,.30f);C3D_FVUnifSet(GPU_VERTEX_SHADER,uFog,5,1/12.f,1,0);teinte(1,1,1,0,0,0);dess(mLis,&m);C3D_FVUnifSet(GPU_VERTEX_SHADER,uFog,6,1/20.f,.8f,0);}
		lum(.30f,.33f,.46f,.14f);teinte(1,1,1,0,0,0);for(int s=0;s<2;s++){m=at(s?.99f:-.99f,0,-.12f,s?PI:0,1);Mtx_RotateY(&m,s?porteA:-porteA,true);dess(mBatt,&m);}
		lampe_(0,1.6f,-1.5f,7,.10f*porteA,.13f*porteA,.22f*porteA);}
	else if(scene>=HALL)sana(m);
	else if(scene==CHAPELLE){
		C3D_FVUnifSet(GPU_VERTEX_SHADER,uFog,4.5f,1/14.f,1,0);C3D_FVUnifSet(GPU_VERTEX_SHADER,uLdir,-.30f,.86f,-.40f,0);teinte(1,1,1,0,0,0);lum(1,1,1,0);dess(mVit,&m);
		float f=.92f+.05f*sinf(temps*9)+.05f*sinf(temps*23),b=ac[NIKO].a;lum(.20f,.24f,.40f,.13f);if(lampeN)lampe_(ac[NIKO].x+sinf(b)*.4f,1.25f,ac[NIKO].z+cosf(b)*.4f,7.2f,1.75f*f,1.18f*f,.68f*f);dess(mNef,&m);
		C3D_Mtx c=at(0,4.72f,16.5f,0,1.25f);Mtx_RotateZ(&c,C.ang,true);dess(mCloche,&c);C3D_Mtx k=fils(&c,0,-.40f,0,0,0,-C.ang*1.5f);dess(mMart,&k);
		static const float TB[4]={1.45f,1.18f,1.02f,.92f};for(int i=0;i<4;i++){m=at(XB[cloN(i)],1.60f,15.25f,0,TB[i]);Mtx_RotateX(&m,K.amp[i]*.55f*sinf(temps*11),true);if(etat==CARILLON&&K.amp[i]>.05f)teinte(1.25f,1.2f,1.1f,.10f*K.amp[i],.08f*K.amp[i],.03f*K.amp[i]);dess(mClo,&m);teinte(1,1,1,0,0,0);}
		lum(.27f,.31f,.46f,.18f);C3D_FVUnifSet(GPU_VERTEX_SHADER,uLcol,.62f*f,.46f*f,.28f*f,0);}
	else{
		C3D_FVUnifSet(GPU_VERTEX_SHADER,uFog,3.5f,1/12.5f,1,0);lum(.36f,.42f,.63f,.24f);C3D_FVUnifSet(GPU_VERTEX_SHADER,uLdir,-.35f,.80f,-.48f,0);teinte(1,1,1,0,0,0);
		float f=.92f+.05f*sinf(temps*9)+.05f*sinf(temps*23),b=ac[NIKO].a;if(lampeN)lampe_(ac[NIKO].x+sinf(b)*.5f,1.15f,ac[NIKO].z+cosf(b)*.5f,6.8f,2.1f*f,1.45f*f,.80f*f);else if(etat!=MENU&&etat!=MICRO&&etat!=NOMME)lampe_(-1,1.0f,3.5f,6.5f,1.5f*f,1.0f*f,.55f*f);
		float fx=cam.lx-cam.x,fz=cam.lz-cam.z,l=hypotf(fx,fz)+.001f;fx/=l;fz/=l;
		for(int i=0;i<NBLOC;i++){float dx=BLOC[i][0]-cam.x,dz=BLOC[i][1]-cam.z,av=dx*fx+dz*fz,lat=fabsf(dx*fz-dz*fx);if(av<-7.1f||av>22.8f||lat>fmaxf(av,0)*.70f+8.4f)continue;dess(mFo+i,&m);}
		if(barr<1&&cam.z>16){float k=barr*barr*(3-2*barr);m=at(barr>0?.05f*sinf(temps*47)*(1-barr):0,-8.5f*k,0,0,1);dess(mBarr,&m);}
		m=at(0,0,0,0,1);if(cam.z<18)dess(mPorteS,&m);if(cam.z>32)dess(mChap,&m);
		if(hypotf(cam.x-CLX,cam.z-CLZ)<17){m=at(CLX,0,CLZ,0,1);dess(mPort,&m);C3D_Mtx c=at(CLX,2.84f,CLZ,0,1);Mtx_RotateZ(&c,C.ang,true);dess(mCloche,&c);if(sonne&2){C3D_Mtx k=fils(&c,0,-.40f,0,0,0,-C.ang*1.5f);dess(mMart,&k);}}
		for(int i=0;i<3;i++){m=at(i==0?V1X:i==1?V2X:-1.f,0,i==0?V1Z:i==1?V2Z:3.5f,0,1);if(hypotf(m.r[0].w-cam.x,m.r[2].w-cam.z)>16)continue;dess(mVeil,&m);float k=i<2?flamme[i]:1;if(k>.02f){teinte(2,2,2,.4f,.3f,.1f);dess(mFlam,&m);teinte(1,1,1,0,0,0);}}
		lum(.30f,.34f,.50f,.20f);C3D_FVUnifSet(GPU_VERTEX_SHADER,uLcol,lampeN?.62f*f:.8f*f,lampeN?.46f*f:.56f*f,lampeN?.28f*f:.34f*f,0);}
	teinte(1,1,1,0,0,0);bool loin=etape==S_NIKO&&sourd;
	for(int i=0;i<NA;i++){Acteur*a=&ac[i];if(!a->la)continue;float d=hypotf(a->x-cam.x,a->z-cam.z);if(d>(loin?30:21)||d<.42f||(etat==JEU&&!D.on&&i==BLUE&&suit&&cacheB(d))||(etat==PRIS&&i==H)||(etat==CROCHET&&i==BLUE)||(Sa.jk>.5f&&i!=H)||(Sa.cache&&i==H))continue;
		if(i==VIDE)teinte(1.05f,1.05f,1.05f,.015f,.017f,.022f);else if(loin&&i!=NIKO){float k=clampf((d-3)/11,0,1);teinte(1+1.4f*k,1+1.1f*k,1+.7f*k,.24f*k,.18f*k,.10f*k);}
		m=at(a->x,0,a->z,a->a,TAILLE[i]);dessPerso(i,&m,&a->p,a->voile,i==VIDE?yeux?2:oreilles:a->peur>0&&i!=CINQ?2:a->face?a->face:a->clin<0?1:0);teinte(1,1,1,0,0,0);}}
static void scene3D(float iod){
	C3D_Mtx pr,vw,m;Mtx_PerspStereoTilt(&pr,C3D_AngleFromDegrees(46),400.f/240,.12f,60,iod,3.2f,false);Mtx_LookAt(&vw,FVec3_New(cam.x,cam.y,cam.z),FVec3_New(cam.lx,cam.ly,cam.lz),FVec3_New(0,1,0),false);Mtx_Multiply(&VP,&pr,&vw);
	brume=scene>=HALL?Sa.jk>.5f?0xFFD6E8F2:Sa.nuitK>.02f&&!D.on?0xFF000000:0xFF14110B:scene!=MAISON?0xFF1C140E:0xFF24170E;etat3D();C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,uVp,&VP);
	monde();
	etatAlpha(false);lum(1,1,1,0);C3D_FVUnifSet(GPU_VERTEX_SHADER,uLcol,0,0,0,0);teinte(1,1,1,0,0,0);
	Mtx_Identity(&m);C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,uMdl,&m);buf(dyn[dynB]);if(nOmb)C3D_DrawArrays(GPU_TRIANGLES,0,nOmb);if(nAlp)C3D_DrawArrays(GPU_TRIANGLES,nOmb,nAlp);etatAlpha(true);if(nAdd&&ecoute<.3f)C3D_DrawArrays(GPU_TRIANGLES,nOmb+nAlp,nAdd);}

// ------------------------------------------------------------------ interface
#define CO(r,g,b,a) C2D_Color32(r,g,b,a)
enum{G_=0,C_=C2D_AlignCenter,D_=C2D_AlignRight};
static void txtF(C2D_Font fo,float x,float y,float s,u32 c,int al,float lw,const char*f,...){char b[400];va_list a;va_start(a,f);vsnprintf(b,400,f,a);va_end(a);C2D_Text t;C2D_TextFontParse(&t,fo,tbuf,b);C2D_TextOptimize(&t);if(lw>0)C2D_DrawText(&t,C2D_WithColor|C2D_WordWrap|al,x,y,.5f,s,s,c,lw);else C2D_DrawText(&t,C2D_WithColor|al,x,y,.5f,s,s,c);}
#define txt(...) txtF(police,__VA_ARGS__)
static void txtO(float x,float y,float s,u32 c,int al,const char*b){txt(x+1,y+1,s,CO(4,4,10,(c>>24)),al,0,"%s",b);txt(x,y,s,c,al,0,"%s",b);}
static void R_(float x,float y,float w,float h,u32 c){C2D_DrawRectSolid(x,y,.5f,w,h,c);}
static void cadre(float x,float y,float w,float h,u32 f,u32 b){R_(x,y,w,h,b);R_(x+1,y+1,w-2,h-2,f);}
#define OR_ CO(214,170,96,255)
#define PALE CO(232,226,214,255)
#define KO(r,g,b) (0xFF000000u|(b)<<16|(g)<<8|(r))
static const u32 NC[NA]={KO(222,170,112),KO(134,182,255),KO(120,214,160),KO(238,92,104),KO(206,200,226),KO(150,150,160)};
static void bordN(float k,u32 rvb){int a=255*clampf(k,0,1);u32 c=(rvb&0xFFFFFF)|(u32)a<<24,z=rvb&0xFFFFFF;C2D_DrawRectangle(0,0,.5f,110,240,c,z,c,z);C2D_DrawRectangle(290,0,.5f,110,240,z,c,z,c);C2D_DrawRectangle(0,0,.5f,400,70,c,c,z,z);C2D_DrawRectangle(0,170,.5f,400,70,z,z,c,c);}
static void titre(float y,float a){txtF(titreF,200,y,1.9f,CO(238,92,104,255*a),C_,0,"Angel");txtF(titreF,200,y+56,1.12f,CO(232,226,214,255*a),C_,0,"and the Last Sense");}
static void bordV(float k){u32 a=CO(92,150,96,96*k),z=CO(92,150,96,0);C2D_DrawRectangle(0,0,.5f,90,240,a,z,a,z);C2D_DrawRectangle(310,0,.5f,90,240,z,a,z,a);C2D_DrawRectangle(0,170,.5f,400,70,z,z,a,a);}      // l'odeur de camphre, que seul Elior remarque à temps
static void lettres2D(void){                                       // le tableau, vu depuis le fauteuil
	R_(0,0,400,240,CO(8,10,11,255));
	if(Le.ph==0){float k=(Le.non>0&&fmodf(Le.non,.16f)<.08f)?.25f:1-.05f*(sinf(temps*37)>.93f);cadre(90,8,220,206,CO(226*k,220*k,196*k,255),CO(70,70,66,255));static const float T[7]={6.4f,4.4f,3.0f,2.0f,1.35f,.9f,.62f};char b[2]={MOT[Le.n],0};float t=T[Le.n];txt(200,104-t*13.5f,t,CO(20,20,24,255*(k<.5f?0:1)),C_,0,"%s",b);
		txt(200,220,.66f,CO(170,176,190,255),C_,0,Le.non>0?"« Non. »":Le.n==0?"« Lisez la lettre. »":Le.n<6?"« Ligne suivante. »":"« La dernière. Rapprochez-vous. »");}
	else if(Le.ph==1){if(Le.t>.7f)txt(200,108,.86f,CO(200,204,214,255*clampf((Le.t-.7f)*2,0,1)),C_,0,"« Et là, qui voyez-vous ? »");}
	else if(Le.ph==2&&photoT.data&&phBuf){static const Tex3DS_SubTexture st={PHW,PHH,0,1,1,1-PHH/256.f};C2D_Image im={&photoT,&st};float a=clampf(Le.t*5,0,1),z=1.20f+Le.t*.035f;R_(0,0,400,240,CO(0,0,0,255));C2D_ImageTint ti;C2D_PlainImageTint(&ti,CO(0,0,0,255),1-a);C2D_DrawImageAt(im,200-PHW*z/2,120-PHH*z/2,.5f,&ti,z,z);for(int i=0;i<48;i++)R_(0,i*5+fmodf(temps*14,5),400,1,CO(0,0,0,46));bordN(.8f,CO(0,0,0,0));}}
static void haut2D(void){
#ifdef VUE
	return;
#endif
	C3D_DepthTest(false,GPU_ALWAYS,GPU_WRITE_COLOR);C3D_AlphaTest(false,GPU_ALWAYS,0);C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_SRC_ALPHA,GPU_ONE_MINUS_SRC_ALPHA,GPU_SRC_ALPHA,GPU_ONE_MINUS_SRC_ALPHA);
	if(etat==ZONES){bordN(.85f,CO(4,5,10,0));titre(28,1);int q=svOK?sv.huile[0]>>8:0,n=0;for(int i=0;i<NSOUV;i++)n+=q>>i&1;char b[48];snprintf(b,48,n==1?"1 chose de la maison sur 18":"%d choses de la maison sur 18",n);txtO(200,188,.78f,PALE,C_,"Les choses déjà trouvées restent trouvées.");txtO(200,210,.70f,OR_,C_,b);return;}
	if(etat==MENU){bordN(.75f,CO(4,5,10,0));titre(28,clampf(tEtat-.8f,0,1));if(fmodf(temps,1.6f)<1.15f)txtO(200,188,.86f,PALE,C_,peutCont()?zmaxS()>0?"A : continuer    X : nouvelle    Y : zones":"A : continuer     X : nouvelle partie":"A : commencer");txtO(6,222,.6f,CO(170,176,196,255),G_,"Un jeu de DidiKaria");txtO(394,222,.6f,CO(170,176,196,255),D_,"Démo " VERSION);R_(0,0,400,240,CO(2,2,6,255*clampf(1-tEtat/1.4f,0,1)));return;}
	if(etat==MICRO){R_(0,0,400,240,CO(2,2,6,150+40*clampf(tEtat,0,1)));txtO(200,84,1.05f,PALE,C_,"Ne fais aucun bruit.");txtO(200,114,.78f,CO(176,182,200,255),C_,"Le jeu écoute la pièce où tu es.");R_(0,0,400,240,CO(2,2,6,255*clampf(tEtat-3.4f,0,1)));return;}
	if(etat==NOMME){R_(0,0,400,240,CO(2,2,6,255));float a=clampf(tEtat/.8f,0,1);txt(200,70,.86f,CO(232,226,214,255*a),C_,360,"Il y a un an, elle n'était personne.\nVous lui avez donné une chaise,\net un prénom.");txt(200,150,.86f,CO(214,170,96,255*a),C_,0,"Lequel ?");return;}
	if(etat==NOIR){R_(0,0,400,240,CO(0,0,0,255));return;}
	if(etat==FIN){R_(0,0,400,240,CO(0,0,0,255));float a=clampf(tEtat/1.5f,0,1);txt(200,40,.95f,CO(232,226,214,255*a),C_,0,"Personne n'a appuyé sur cinq.");txt(200,70,.80f,CO(176,182,200,255*a),C_,0,"Retiens ton souffle.");txt(200,118,.72f,CO(214,170,96,255*a),C_,0,"À suivre : la suite 505");txt(200,142,.66f,CO(150,156,176,255*a),C_,0,"%d min %02d     Il t'a touché %d fois.",(int)tJeu/60,(int)tJeu%60,prises);if(tEtat>2.5f)txt(200,200,.8f,PALE,C_,0,"A : retour au début");return;}
	if(noir)R_(0,0,400,240,CO(0,0,0,255));
	if(etat==LETTRES){lettres2D();return;}
	if(etat==TITRE){float a=clampf((tEtat-1.2f)/1.2f,0,1)*clampf(7.6f-tEtat,0,1);titre(46,a);if(etape==F_DEP||etape==S_HALL||etape==H_REC){float b=clampf((tEtat-3.4f)/1.0f,0,1)*clampf(7.6f-tEtat,0,1);txt(200,172,.86f,CO(176,182,200,255*b),C_,0,etape==H_REC?"3.  Le grand hôtel fermé":etape==S_HALL?"2.  Le sanatorium":"1.  La forêt aux cloches");}return;}
	if(etat==PRIS){float k=clampf((tEtat-1.0f)/.25f,0,1);bordN(clampf(tEtat,0,.9f),CO(0,0,0,0));R_(0,0,400,240,CO(0,0,0,255*k));if(tEtat>1.9f)txt(200,108,.86f,CO(200,196,206,255*clampf((tEtat-1.9f)*1.4f,0,1)*clampf((4.6f-tEtat)*2,0,1)),C_,0,Et.scn==4?"Il n'était pas parti.":"Une main se pose sur toi.");return;}
	if(ecoute>.01f){R_(0,0,400,240,CO(2,3,10,150*ecoute));for(int i=0;i<4;i++)if(onde[i]>0){float q=(1-onde[i])*230+8;u32 c=CO(180,206,255,190*onde[i]*ecoute);for(int k=0;k<40;k++){float a=k*PI/20,b=(k+1)*PI/20;C2D_DrawLine(200+cosf(a)*q,105+sinf(a)*q*.62f,c,200+cosf(b)*q,105+sinf(b)*q*.62f,c,2,.5f);}}
		u32 c=CO(214,170,96,235*ecoute);C2D_DrawCircleSolid(200,99,.5f,13,c);C2D_DrawTriangle(200,99,c,189,134,c,211,134,c,.5f);u32 n=CO(6,6,14,255*ecoute);C2D_DrawCircleSolid(200,99,.5f,10,n);C2D_DrawTriangle(200,99,n,192,131,n,208,131,n,.5f);}
	if(scene>=HALL&&!noir){if(Sa.jk>.5f){bordN(.42f,CO(255,248,226,0));}float a=1-fabsf(2*Sa.jk-1);if(a>.01f)R_(0,0,400,240,CO(255,250,236,255*a));if(Sa.cache&&scene<RECEP){R_(0,0,400,46,CO(6,7,9,255));for(int i=0;i<4;i++)R_(0,46+i*5,400,5,CO(6,7,9,200-i*48));}}
	if(scene==ETAGE&&Sa.cache&&!D.on&&etat!=PRIS){u32 n=CO(5,4,5,255),z=CO(5,4,5,0);R_(0,0,112,240,n);R_(288,0,112,240,n);C2D_DrawRectangle(112,0,.5f,34,240,n,z,n,z);C2D_DrawRectangle(254,0,.5f,34,240,z,n,z,n);R_(0,0,400,14,n);R_(0,226,400,14,n);if(Et.scn==3)R_(0,0,400,240,CO(0,0,0,255*clampf(Et.t*4,0,1)*clampf((6.8f-Et.t)*2,0,1)));}      // par la fente des portes
	if(scene>=RECEP&&!D.on&&etat==JEU&&Et.odeur>.02f)bordN(.75f*Et.odeur*(.85f+.15f*sinf(temps*3)),CO(0,0,0,0)),bordV(Et.odeur);
	if(Et.flash>.01f)R_(0,0,400,240,CO(150,236,196,230*Et.flash));
	if(W.on&&!D.on&&Sa.jk<.5f&&!Sa.nuit&&scene<RECEP&&(etat==POUSSE||etat==CODEG||etat==JEU||etat==CROCHET||etat==CARILLON||etat==PAUSE))bordN(clampf((5.5f-dVide())/5,0,scene==MAISON?.6f:.9f)*(.82f+.18f*sinf(temps*5)),CO(0,0,0,0));
	if(oeilK>.02f){R_(0,0,400,240,CO(255,120,30,22*oeilK));for(int i=0;i<60;i++)R_(0,i*4+fmodf(temps*9,4),400,1,CO(0,0,0,40*oeilK));u32 c=CO(255,190,110,150*oeilK);for(int k=0;k<4;k++){float x=k&1?372:16,y=k&2?212:20;R_(x,y,12,1,c);R_(k&1?x+11:x,k&2?y-11:y,1,12,c);}}
	if(etat==PASSE){R_(0,0,400,240,CO(0,0,0,255*clampf(tEtat/.45f,0,1)));return;}
	if(etat==CROCHET){cadre(50,8,300,24,CO(8,9,18,215),OR_);txt(200,10,.76f,PALE,C_,0,G.fin>0?"La serrure s'ouvre.":"Soulève chaque goupille et écoute.");return;}
	if(etat==TIRE){cadre(70,8,260,24,CO(8,9,18,215),OR_);txt(200,10,.76f,PALE,C_,0,C.n>=3?"...":"Tire la corde.  %d / 3",C.n);return;}
	if(etat==CARILLON){cadre(38,8,324,24,CO(8,9,18,215),OR_);txt(200,10,.76f,PALE,C_,0,K.fin>0?"...":"Rejoue l'air entendu derrière la porte.");return;}
	if(scene==DORT&&etape==S_LITS&&!D.on&&etat!=PAUSE&&!Sa.parle&&Sa.jk<.5f)txtO(200,Sa.cache?52:20,1.0f,CO(238,120,120,255),C_,"Ils se taisent.");
	if(Sa.nuit&&!D.on&&etat==JEU&&Sa.jk<.5f&&Sa.echo>.01f){float s=-sinf(Sa.echoA),c=cosf(Sa.echoA);u32 k=CO(150,170,210,120*Sa.echo),z=CO(150,170,210,0);if(s>.35f)C2D_DrawRectangle(330,0,.5f,70,240,z,k,z,k);else if(s<-.35f)C2D_DrawRectangle(0,0,.5f,70,240,k,z,k,z);if(c<-.5f)C2D_DrawRectangle(0,190,.5f,400,50,z,z,k,k);else if(c>.5f)C2D_DrawRectangle(0,0,.5f,400,50,k,k,z,z);}      // de quel côté il marche
	if(D.on&&Sa.nuitK>.01f)R_(0,14,400,212,CO(0,0,0,255*Sa.nuitK));
	if(etat==CODEG){cadre(50,8,300,24,CO(8,9,18,215),OR_);txt(200,10,.76f,PALE,C_,0,Gr.non>0?"Elle grince. Rien ne s'ouvre.":"Trois chiffres : I, II, III.");if(bruitT>0)txtO(200,212,.72f,CO(238,120,120,255),C_,"Il t'a entendu.");return;}
	if(etat==MAIN){cadre(6,162,388,72,CO(8,9,18,226),NC[NIKO]);txt(18,164,.80f,NC[NIKO],G_,0,"%s",NOM[NIKO]);txt(18,182,.82f,PALE,G_,364,Mn.q?"Tu as peur ?":"Tu me vois ?");txtO(200,22,.72f,CO(134,182,255,255),C_,"R : serrer sa main.   Une fois : oui.   Deux fois : non.");for(int i=0;i<Mn.n&&i<8;i++)C2D_DrawCircleSolid(200-(fminf(Mn.n,8)-1)*9+i*18,140,.5f,i==Mn.n-1?5+4*Mn.p:5,OR_);return;}
	if(etat==POUSSE){txtO(200,206,.72f,PALE,C_,"Maintiens A pour pousser.     B : lâcher");if(bruitT>0)txtO(200,186,.72f,CO(238,120,120,255),C_,"Il t'a entendu.");}
	if(etat==SILENCE){txtO(200,206,.86f,PALE,C_,"Ne fais aucun bruit.");if(tEtat>11.5f)R_(0,0,400,240,CO(0,0,0,255*clampf((tEtat-11.5f)*1.6f,0,1)));return;}
	if(D.on){R_(0,0,400,14,CO(0,0,0,255));if(!D.plein||D.pause>0||D.att)R_(0,226,400,14,CO(0,0,0,255));}
	if(D.on&&D.mic>0&&D.mic<8){txtO(200,204,.86f,PALE,C_,D.micB?"Il t'a entendu. Toi.":"Il écoute.");}
	if(D.on&&D.plein&&D.pause<=0&&!D.att){bool q=D.qui>=0;cadre(6,162,388,72,CO(8,9,18,226),q?NC[D.qui]:CO(92,96,116,255));int n=D.a;if(n>D.n)n=D.n;while(n<D.n&&((u8)D.t[n]&0xC0)==0x80)n++;
		if(q)txt(18,164,.80f,NC[D.qui],G_,0,"%s",NOM[D.qui]);txt(q?18:200,q?182:176,.78f,q?CO(240,238,234,255):CO(184,190,208,255),q?G_:C_,364,"%.*s",n,D.t);if(D.a>=D.n&&fmodf(temps,.8f)<.5f)C2D_DrawTriangle(378,225,OR_,388,225,OR_,383,231,OR_,.5f);}
	if(D.on&&Et.num>0&&scene==ETAGE&&ac[H].z>32.7f){cadre(172,20,56,46,CO(20,14,10,255),CO(200,156,80,255));txt(200,24,1.5f,CO(255,190,90,255),C_,0,"%d",Et.num);}
	if(etat==JEU&&!D.on&&scene==ETAGE&&Et.vu>.03f&&!Sa.cache){float k=Et.vu;u32 c=Et.mode?CO(238,92,104,255):CO(230,214,150,255);R_(160,14,80,4,CO(20,20,30,220));R_(160,14,80*k,4,c);C2D_DrawEllipseSolid(188,20,.5f,24,12,c);C2D_DrawCircleSolid(200,26,.5f,4,CO(10,10,16,255));}
	if(etat==JEU&&!D.on&&Et.niv==1&&scene==ETAGE&&Et.dans>.7f&&!(vus>>18&1)){static const char*const O[8]={"Violette, et tabac froid.","Violette.","Savon.","Tabac froid.","Violette, et poussière.","Tabac froid, et cire.","Lavande.","Rien. Même pas la poussière."};bool c=Et.odeur>.62f;txtO(200,34,.80f,CO(150,206,150,255*clampf(Et.dans-.7f,0,1)),C_,c?"Du camphre. Il couvre tout le reste.":O[(Et.k-cible+8)&7]);}
	if(etat==JEU&&!D.on&&scene==ETAGE&&Sa.cache){
		if(Et.scn==1)txtO(200,212,.72f,PALE,C_,"Il arrive.");else if(Et.scn==2)txtO(200,212,.78f,CO(238,120,120,255),C_,Et.t>.6f?"Retiens ton souffle.":"");
		else if(Et.scn==4){if(Et.t>9)txtO(200,24,.78f,CO(134,200,140,255),C_,"L'odeur n'est pas partie.");if(Et.t>2)txtO(200,212,.72f,PALE,C_,"A : sortir     Y : sauter ailleurs");}
		else if(Et.scn!=3)txtO(200,212,.72f,Et.sait?CO(238,120,120,255):PALE,C_,Et.sait?(Et.saut>0?"Il sait où tu es.":"Il sait où tu es.  Y : sauter !"):Et.saut>0?"A : sortir":"A : sortir     Y : sauter ailleurs");return;}
	if(etat==JEU&&!D.on&&scene>=RECEP&&Et.vise){txtO(200,212,.72f,Et.vok?CO(150,236,196,255):CO(170,120,120,255),C_,Et.vok?"Lâche Y pour sauter.":"Pas de place.");return;}
	if(etat==JEU&&!D.on&&Et.scn==1&&!inter){txtO(200,212,.78f,CO(238,120,120,255),C_,"Cache-toi dans l'armoire.");return;}
	if(etat==JEU&&!D.on){if(inter){char b[64];snprintf(b,64,"A : %s",nomI(inter-1));float w=strlen(b)*8.0f+30;cadre(200-w/2,196,w,24,CO(8,9,18,226),OR_);txt(200,198,.82f,PALE,C_,0,"%s",b);}
		else if(etape==E_APRES&&!oeil&&tEtat<14)txtO(200,212,.66f,CO(255,190,110,255),C_,"Y : ouvrir l'œil d'Angel");
		else if(Sa.cache)txtO(200,212,.72f,PALE,C_,"A : sortir");
		else if(scene>=HALL&&H==BLUE&&Sa.jadis)txtO(200,212,.72f,CO(90,64,40,255),C_,"Y : revenir     L / R : regarder");
		else if(Sa.nuit&&bruitT<=0){if(Sa.mur)txtO(200,212,.72f,CO(134,182,255,255),C_,"Y : toucher le mur");else if(tEtat<9)txtO(200,212,.72f,CO(150,156,176,255),C_,"La sortie est là où ils sont entrés.");}
		else if(scene==HALL&&!Sa.nv&&etape==S_HALL)txtO(200,212,.72f,CO(134,182,255,255),C_,Sa.mur?"Y : toucher le mur":"Approche-toi d'un mur.");
		else if(bruitT>0&&chasseur())txtO(200,212,.72f,CO(238,120,120,255),C_,"Il t'a entendu.");
		else if(tuto>0&&scene>=RECEP)txtO(200,212,.62f,CO(214,218,230,255*clampf(tuto,0,1)),C_,scene==RECEP?"X : allumer ou éteindre la lampe":"Il te voit, maintenant.   X : lampe   Y maintenu : sauter");
		else if(tuto>0)txtO(200,212,.62f,CO(214,218,230,255*clampf(tuto,0,1)),C_,etape==V_FUITE?"Marche doucement.     Y : lancer une pierre":scene==DORT?etape==S_NIKO?"B : courir     L / R : regarder derrière toi":"Quand ils se taisent, ne bouge plus.":scene==SOUS?"Évite le verre.     Y contre un mur : autrefois":scene>=FORET?"L / R : tourner la caméra     B : courir":"Pad circulaire : bouger     L / R : tourner la caméra");}
	if(toast!=0){float k=clampf(fabsf(toast)*2,0,1);txtO(392,6,.75f,CO(240,224,190,255*k),D_,toast>0?"Partie sauvegardée":"Sauvegarde impossible");}
	if(etat==PAUSE){R_(0,0,400,240,CO(2,2,6,180));txt(200,76,1.5f,PALE,C_,0,"Pause");txt(200,126,.82f,CO(190,196,212,255),C_,0,"START : reprendre\nSELECT : revenir au début");if(nSouv(0,NSOUV))txt(200,196,.72f,OR_,C_,0,"Choses de la maison : %d / 18",nSouv(0,NSOUV));}
	if(noirF>0)R_(0,0,400,240,CO(0,0,0,255*clampf(noirF,0,1)));}
static bool perf;static float ips=60;
static float mx(float x){return scene==RECEP?98-x*12:scene==ETAGE?98-x*8:scene==SOUS?98-x*8.4f:scene==EXAM?98-x*24:scene==DORT?98-x*6.6f:scene==FORET?97-(x+1.f)*3.42f:98-x*9.6f;}
static float my(float z){return scene==RECEP?182-z*12.6f:scene==ETAGE?191-z*5.35f:scene==SOUS?190-z*8.6f:scene==EXAM?182-z*24:scene==DORT?191-z*6.6f:scene==FORET?190-(z+1)*3.42f:188-z*9.6f;}
static void piece(float x0,float z0,float x1,float z1,u32 f,u32 b){cadre(mx(x1),my(z1),mx(x0)-mx(x1),my(z0)-my(z1),f,b);}
static const char*but(void){switch(etape){case E_TABLE:return porte?"Pose les cinq assiettes sur la table.":"Mets la table.";case E_APRES:return "Va voir dans le couloir.";case E_COULOIR:return "Contourne-le et rejoins l'entrée.";
	case F_DEP:return "Suis le sentier.";case F_BATTANT:return vus&1024?"Écoute derrière les portes.":"Trouve un battant de cloche.";case F_SERRURE:return "Crochète la serrure de la maison.";case F_PORTE:return "Accroche le battant à la cloche.";case F_CHAPELLE:return "Suis le nouveau sentier.";case C_NEF:return "Trouve comment sonner la cloche.";case C_CARILLON:return "Rejoue l'air sur les quatre cloches.";case C_CORDE:return "Tire la corde, derrière la table.";case V_FUITE:return "Rejoins la porte, sans bruit.";case S_HALL:return "Trouve la clé du dortoir.";case S_CLE:return "Ouvre la porte du dortoir.";case S_NIKO:return "Rejoins les autres.";case S_LITS:return lues>>LB&1?"Remets ce lit à sa place d'autrefois.":"Un seul lit a changé de place.";case S_SOUS:return "Trouve les trois chiffres de la grille.";case S_EXAM:return vus2&2?"Touche le mur, près du lit.":"Assieds-toi devant le tableau.";case S_AVEUGLE:return "Rejoins l'entrée du hall.";case H_REC:return vus&256?"Monte par l'escalier.":vus&128?"Entre dans l'ascenseur.":"Trouve quelqu'un à la réception.";case H_ET1:return vus>>18&1?"Retourne à la grille de l'escalier.":"Violette et tabac : trouve leur chambre.";case H_ET2:return vus>>18&1?"Retourne à la grille de l'escalier.":"Trouve le miroir qui ment.";case H_ETAGE:return Et.scn?Et.scn==1?"Cache-toi.":"...":vus>>(9+cible)&1?"Prends la clé dans cette chambre.":"Quelle chambre vous attend ?";case H_CLE:return "Rejoins l'ascenseur.";}return "...";}
static void serrure2D(void){cadre(20,24,280,184,CO(96,74,40,255),CO(214,170,96,255));R_(24,28,272,176,CO(58,44,28,255));
	for(int i=0;i<4;i++){float x=32+i*64,y=178-G.h[i]*110;bool c=i==G.cur&&!G.mis[i];float tr=G.bon[i]&&!G.mis[i]?sinf(temps*60)*1.2f:0;R_(x+12,36,40,158,CO(28,22,18,255));
		for(int k=0;k<9;k++){float a=38+k*(y-22-38)/9;R_(x+22+(k&1)*8,a,8,2,CO(150,150,160,255));}
		R_(x+16+tr,y-22,32,44,G.mis[i]?CO(236,196,96,255):c?CO(206,190,160,255):CO(150,136,116,255));R_(x+16+tr,y-22,32,3,CO(255,236,190,255));C2D_DrawTriangle(x+16+tr,y+22,CO(120,96,60,255),x+48+tr,y+22,CO(120,96,60,255),x+32+tr,y+32,CO(120,96,60,255),.5f);if(c)R_(x+12,198,40,3,OR_);}
	txt(160,4,.66f,PALE,C_,0,"Soulève au stylet, lâche quand ça sonne.");txt(160,214,.6f,CO(170,176,196,255),C_,0,"Ou croix directionnelle, puis A.     B : arrêter");}
static void corde2D(void){float y=70+C.corde*95;R_(60,24,200,8,CO(70,52,40,255));C2D_DrawLine(160,32,CO(150,120,80,255),160,y,CO(190,156,104,255),7,.5f);for(int i=0;i<(int)((y-32)/9);i++)C2D_DrawLine(157,36+i*9,CO(96,74,48,255),163,40+i*9,CO(96,74,48,255),2,.5f);C2D_DrawCircleSolid(160,y+8,.5f,13,CO(206,170,112,255));C2D_DrawCircleSolid(160,y+8,.5f,8,CO(150,118,74,255));
	for(int i=0;i<3;i++)C2D_DrawCircleSolid(136+i*24,206,.5f,7,i<C.n?OR_:CO(40,42,58,255));txt(160,218,.62f,CO(170,176,196,255),C_,0,"Au stylet, vers le bas.  Ou croix bas.");}
static void carillon2D(void){static const float T[4]={1.2f,1.02f,.9f,.8f};R_(16,30,288,6,CO(110,96,80,255));
	for(int i=0;i<4;i++){float x=52+i*72,s=T[i],d=K.amp[i]*7*sinf(temps*11),y=46;bool c=i==K.cur;u32 a=K.amp[i]>.1f?CO(255,226,150,255):c?CO(222,184,110,255):CO(176,144,88,255),b=CO(120,94,56,255);cadre(x-34,38,68,132,CO(16,17,30,255),c?OR_:CO(50,54,76,255));
		C2D_DrawLine(x,36,b,x+d*.4f,y+6,b,3,.5f);C2D_DrawTriangle(x+d*.4f,y,a,x+d-26*s,y+82*s,b,x+d+26*s,y+82*s,b,.5f);R_(x+d*.6f-13*s,y+12*s,26*s,42*s,a);C2D_DrawTriangle(x+d*.8f-13*s,y+52*s,a,x+d-28*s,y+84*s,b,x+d+28*s,y+84*s,b,.5f);R_(x+d-28*s,y+82*s,56*s,6,a);C2D_DrawCircleSolid(x+d*1.3f,y+94*s,.5f,6*s,b);}
	if(K.n>=12){int m=0;for(int k=5;k>0&&!m;k--){bool ok=true;for(int j=0;j<k;j++)ok&=K.h[5-k+j]==AIR[j];if(ok)m=k;}for(int i=0;i<5;i++)C2D_DrawCircleSolid(136+i*12,14,.5f,4,i<m?OR_:CO(40,42,58,255));}
	else txt(160,6,.62f,CO(170,176,196,255),C_,0,"Touche une cloche.  Ou gauche / droite, puis A.");
	cadre(12,178,186,30,K.air>0?CO(40,58,96,255):CO(16,17,30,255),NC[BLUE]);txt(105,184,.70f,PALE,C_,0,K.air>0?"Blue fredonne...":"X : réécouter l'air");cadre(208,178,100,30,CO(16,17,30,255),CO(60,64,84,255));txt(258,184,.70f,PALE,C_,0,"B : arrêter");}
static void jauge(void){R_(202,152,102,8,CO(30,32,48,255));R_(202,152,102*clampf(fmaxf(Ch.niv,bruitT>0?1:0),0,1),8,Ch.niv>.7f||bruitT>0?CO(238,92,104,255):Ch.niv>.25f?OR_:CO(120,190,150,255));}
static int zSel;
static void bas2D(void){C2D_TargetClear(tB,CO(7,8,16,255));C2D_SceneBegin(tB);
	if(etat==ZONES){static const char*const Z[4]={"Prologue.  Cinq assiettes vides","1.  La forêt aux cloches","2.  Le sanatorium","3.  Le grand hôtel fermé"};int q=svOK?sv.huile[0]>>8:0;txt(160,6,.80f,OR_,C_,0,"Choisir une zone");
		for(int i=0;i<4;i++){bool o=i<=zmaxS(),c=i==zSel;float y=30+i*40;cadre(14,y,292,35,c?CO(40,32,20,255):CO(16,17,30,255),c?OR_:CO(60,64,84,255));txt(26,y+8,.76f,o?PALE:CO(80,84,100,255),G_,0,"%s",o?Z[i]:"...");if(o&&i){int n=0;for(int k=0;k<6;k++)n+=q>>((i-1)*6+k)&1;txt(296,y+9,.66f,OR_,D_,0,"%d / 6",n);}}
		txt(160,194,.62f,CO(170,176,196,255),C_,300,"A ou touche : commencer.   B : retour");txt(160,212,.55f,CO(238,150,120,255),C_,0,"Ta partie en cours reprendra depuis cette zone.");return;}
	if(etat==PAUSE&&nSouv(0,NSOUV)){txt(160,4,.76f,OR_,C_,0,"Choses de la maison");for(int i=0;i<NSOUV;i++){bool o=souv>>i&1;float x=12+(i/6)*102,y=30+(i%6)*32;cadre(x,y,98,28,CO(16,17,30,255),o?OR_:CO(44,48,66,255));txt(x+49,y+7,.52f,o?PALE:CO(80,84,100,255),C_,0,"%s",o?SNOM[i]:"...");}return;}
	if(etat==MENU){txt(160,18,.95f,OR_,C_,0,"Commandes");static const char*T[6][2]={{"Pad circulaire","Bouger"},{"L / R","Tourner la caméra"},{"A (ou écran tactile)","Agir, parler"},{"B (maintenir)","Courir"},{"Y","Le pouvoir de chacun"},{"START","Pause"}};
		for(int i=0;i<6;i++){float y=46+i*23;R_(16,y,288,21,i&1?CO(14,15,27,255):CO(20,21,36,255));txt(24,y+1,.74f,OR_,G_,0,"%s",T[i][0]);txt(296,y+1,.74f,PALE,D_,0,"%s",T[i][1]);}
		txt(160,190,.62f,CO(170,176,196,255),C_,0,"Joue avec un casque, dans une pièce calme.");if(!sonOK)txt(160,214,.52f,CO(255,190,90,255),C_,0,"Pas de son : Rosalina, Miscellaneous options, Dump DSP firmware");return;}
	if(etat==MICRO||etat==SILENCE){float k=clampf(micNiv*14,0,1);R_(40,112,240,12,CO(20,21,36,255));R_(40,112,240*k,12,bruitT>0?CO(238,92,104,255):OR_);if(etat==MICRO)txt(160,176,.62f,CO(150,156,176,255),C_,300,etat==MICRO?"Ce jeu utilise le micro et la caméra. Rien ne sort de ta console.":"");if(etat==MICRO)txt(160,136,.7f,CO(150,156,176,255),C_,0,micOK?"Le micro ne se coupe pas.":"Micro introuvable : la partie commence quand même.");return;}
	if(etat==NOIR||etat==NOMME||etat==FIN||etat==PASSE||etat==TITRE||(noir&&etat==JEU)||(etat==PRIS&&tEtat>1.6f))return;
	if(etat==CROCHET){serrure2D();return;}if(etat==TIRE){corde2D();return;}if(etat==CARILLON){carillon2D();return;}
	if(etat==CODEG){static const char*const N[3]={"I","II","III"};for(int i=0;i<3;i++){float x=46+i*76;bool c=i==Gr.cur;cadre(x,24,72,150,CO(26,28,34,255),c?OR_:CO(70,72,84,255));C2D_DrawTriangle(x+36,34,OR_,x+24,50,OR_,x+48,50,OR_,.5f);C2D_DrawTriangle(x+36,164,OR_,x+24,148,OR_,x+48,148,OR_,.5f);cadre(x+12,58,48,82,CO(226,218,196,255),CO(110,96,70,255));txt(x+36,66,2.6f,CO(30,28,30,255),C_,0,"%d",Gr.d[i]);txt(x+36,3,.8f,CO(170,176,196,255),C_,0,"%s",N[i]);}
		cadre(46,184,140,34,CO(40,32,20,255),OR_);txt(116,191,.76f,PALE,C_,0,"A : ouvrir");cadre(194,184,80,34,CO(16,17,30,255),CO(60,64,84,255));txt(234,191,.76f,PALE,C_,0,"B : partir");return;}
	if(etat==LETTRES){if(Le.ph)return;for(int i=0;i<4;i++){float x=16+i*72;bool c=i==Le.sel;cadre(x+2,74,68,100,CO(226,220,196,255),c?OR_:CO(70,70,66,255));char b[2]={Le.ch[i],0};txt(x+36,92,3.0f,CO(24,24,28,255),C_,0,"%s",b);}txt(160,196,.66f,CO(170,176,196,255),C_,0,"Touche la lettre.  Ou gauche / droite, puis A.");return;}
	if(etat==MAIN){cadre(30,60,260,110,CO(16,17,30,255),NC[BLUE]);C2D_DrawCircleSolid(160,108,.5f,22+16*Mn.p,CO(236,150,120,255));txt(160,140,.76f,PALE,C_,0,"Serrer sa main");return;}
	if(etat==POUSSE){cadre(20,60,280,96,CO(16,17,30,255),NC[BLUE]);txt(160,84,1.1f,PALE,C_,0,Sa.parle?"Pousse !":"Lâche !");txt(160,118,.7f,CO(170,176,196,255),C_,0,"Touche ici, ou maintiens A.");R_(30,176,260,10,CO(30,32,48,255));R_(30,176,260*Sa.u/PLT,10,OR_);txt(160,206,.68f,CO(150,156,176,255),C_,0,"B : lâcher le lit");return;}
	u32 t=CO(116,124,152,255),f=CO(18,20,36,255),sb=CO(34,30,46,255);
	if(scene==MAISON){piece(-1,.3f,1,5.2f,f,t);piece(-4.5f,5.2f,4.5f,11.1f,f,t);piece(-4.5f,11.1f,4.5f,18,f,t);R_(mx(1)+1,my(5.2f)-1,17,2,f);R_(mx(1.5f),my(11.1f)-1,28,2,f);piece(-4.5f,5.3f,-3.9f,10.95f,sb,t);piece(3.9f,5.3f,4.5f,10.95f,sb,t);piece(-.9f,7.95f,.9f,8.95f,sb,t);piece(-.72f,13,.72f,15.5f,sb,t);R_(mx(.6f),my(.3f)-2,12,3,etape==E_COULOIR?OR_:t);}
	else if(Sa.nuit&&!D.on){txt(98,92,.8f,CO(70,74,92,255),C_,0,Sa.jk>.5f?"":"...");if(Sa.jk>.5f)goto carte;}
	else if(scene==SOUS){piece(-6,.2f,6,20,f,t);for(int i=0;i<10;i++)piece(RAY[i][0],RAY[i][2]-.24f,RAY[i][1],RAY[i][2]+.24f,sb,t);for(int i=0;i<3;i++){bool b=vus2>>(12+i)&1;float X=mx(TAB[i][0])+(i&1?4:-24),Y=my(TAB[i][1]);R_(mx(TAB[i][0])-1,Y-5,3,10,b?OR_:t);{static const char*const N[3]={"I","II","III"};txt(X+10,Y-9,.62f,b?OR_:CO(150,156,176,255),C_,0,b?"%s %d":"%s",N[i],chiffre(i));}}R_(mx(3.7f),my(20)-1,12,3,OR_);}
	else if(scene==EXAM){piece(-2.8f,0,2.8f,6.4f,f,t);piece(.75f,2.92f,2.75f,3.88f,sb,t);C2D_DrawCircleSolid(mx(0),my(3),.5f,6,vus2&2?t:OR_);R_(mx(.6f),my(6.4f)-1,28,3,t);if(vus2&2)R_(mx(2.8f)-1,my(4.9f),3,18,OR_);}
	else if(scene==RECEP){piece(-6,.2f,6,13,f,t);piece(-4.3f,5,-3.6f,9,sb,t);piece(-3,13,-1,14.4f,vus&128&&!(vus&256)?CO(96,62,34,255):sb,t);piece(2.5f,13,4.5f,14.4f,vus&256?CO(96,62,34,255):sb,t);for(int i=0;i<4;i++)C2D_DrawCircleSolid(mx(i&1?2:-2),my(i&2?9.5f:3.5f),.5f,3,t);if(!(vus&128))C2D_DrawCircleSolid(mx(-3.95f),my(5.6f),.5f,3,OR_);}
	else if(scene==ETAGE){for(int i=0;i<8;i++){float x0,z0,x1,z1;chW(i,0,-2.5f,&x0,&z0);chW(i,4.5f,2.5f,&x1,&z1);bool l=vus>>(9+i)&1,b=l&&i==cible&&(Et.niv==3||vus>>18&1);piece(fminf(x0,x1),fminf(z0,z1),fmaxf(x0,x1),fmaxf(z0,z1),b?CO(96,62,34,255):l?CO(40,42,58,255):f,t);txt((mx(x0)+mx(x1))/2,(my(z0)+my(z1))/2-8,.56f,b?OR_:l?t:PALE,C_,0,"%d",100*Et.niv+1+i);}
		piece(-1.5f,.2f,1.5f,33,f,t);for(int i=0;i<8;i++){float x,z;chW(i,0,-1.5f,&x,&z);R_(mx(x)-1,my(z)-2.5f,3,5,f);}piece(-1,33,1,34.6f,etape==H_CLE?CO(96,62,34,255):sb,etape==H_CLE?OR_:t);}
	else if(scene==HALL){carte:piece(-6,.2f,6,12,f,t);piece(1.6f,7.4f,5,8.1f,sb,t);for(int i=0;i<5;i++){float X=FICH[i][0],Z=FICH[i][1];piece(X-.35f,Z-.46f,X+.35f,Z+.46f,vus>>(19+i)&1?f:sb,t);}R_(mx(.85f),my(12)-1,16,3,etape==S_CLE?OR_:t);R_(mx(-6)-3,my(7.8f),3,9,t);}
	else if(scene==DORT){piece(-4.6f,.2f,4.6f,27,f,t);for(int i=0;i<NLIT;i++){float X=litX(i),Z=litZ(i);bool v=Sa.jk>.5f;if(v?i==LB||(LITS[i]=='.'&&i!=LC):LITS[i]=='.')continue;if(i==LB)litB(&X,&Z);piece(X-1,Z-.47f,X+1,Z+.47f,v?CO(150,176,200,255):LITS[i]=='P'?CO(66,72,82,255):sb,i==LB&&lues>>LB&1?OR_:t);}R_(mx(.65f),my(27)-1,9,3,t);}
	else if(scene==CHAPELLE){piece(-4.2f,.2f,4.2f,18,f,t);for(int i=0;i<5;i++){float z=4+i*2.1f;piece(-3.2f,z-.3f,-1.05f,z+.3f,sb,t);piece(1.05f,z-.3f,3.2f,z+.3f,sb,t);}piece(-.95f,15,.95f,15.5f,sb,etape==C_CARILLON?OR_:t);C2D_DrawCircleSolid(mx(0),my(16.5f),.5f,3.5f,etape==C_CORDE?OR_:t);R_(mx(-4.2f)-3,my(15.6f),3,8,etape==C_NEF?OR_:t);R_(mx(.7f),my(.2f)-2,13,3,t);}
	else if(scene==FORET){cadre(8,8,184,190,CO(52,46,40,255),CO(110,92,66,255));u32 c=CO(120,108,86,255);for(int i=0;i<NCHEM;i++){const float*q=CHEM[i];if(q[5]>0&&!ouverte)continue;C2D_DrawLine(mx(q[0]),my(q[1]),c,mx(q[2]),my(q[3]),c,q[4]*4.4f,.5f);C2D_DrawCircleSolid(mx(q[0]),my(q[1]),.5f,q[4]*(q[4]>2.5f?3.2f:2.2f),c);C2D_DrawCircleSolid(mx(q[2]),my(q[3]),.5f,q[4]*(q[4]>2.5f?3.2f:2.2f),c);}
		u32 n=CO(52,40,36,255);R_(mx(0)-4,my(0)-1,8,3,etape==V_FUITE?OR_:CO(150,60,48,255));if(vus&1024)for(int i=0;i<3;i++)R_(mx(MAIS[i][0])-5,my(MAIS[i][1])-5,10,10,i==1&&sonne&1&&etape<F_PORTE?OR_:n);
		if(vus&256||etape>=F_PORTE){C2D_DrawCircleSolid(mx(CLX),my(CLZ),.5f,4,etape==F_PORTE?OR_:n);}if(etape>=F_BATTANT){u32 h=CO(255,214,140,255);C2D_DrawCircleSolid(mx(V1X),my(V1Z),.5f,2.2f,h);C2D_DrawCircleSolid(mx(V2X),my(V2Z),.5f,2.2f,h);}}
	for(int i=0;i<=CINQ;i++)if(ac[i].la&&scene!=ENTREE&&!(Sa.nuit&&!D.on&&Sa.jk<.5f)&&!(Sa.jk>.5f&&i!=H))C2D_DrawCircleSolid(mx(ac[i].x),my(ac[i].z),.5f,i==H?4:2.8f,NC[i]);
	if(scene!=ENTREE){float a=ac[H].a,x=mx(ac[H].x),y=my(ac[H].z);C2D_DrawTriangle(x-sinf(a)*9,y-cosf(a)*9,PALE,x-cosf(a)*3.5f,y+sinf(a)*3.5f,PALE,x+cosf(a)*3.5f,y-sinf(a)*3.5f,PALE,.5f);}
	cadre(198,30,110,96,inter&&!D.on?CO(96,62,34,255):CO(16,17,30,255),inter||D.on?OR_:CO(60,64,84,255));txt(253,66,.9f,inter||D.on?PALE:CO(90,94,114,255),C_,0,D.on?"Suite":inter?"Agir":"...");
	if(scene==ETAGE){txt(202,127,.56f,CO(150,206,150,255),G_,0,"Camphre");R_(202,143,102,5,CO(30,32,48,255));R_(202,143,102*Et.odeur,5,CO(120,190,120,255));txt(202,148,.56f,OR_,G_,0,"Bruit");R_(202,164,102,4,CO(30,32,48,255));R_(202,164,102*clampf(fmaxf(Ch.niv,bruitT>0?1:0),0,1),4,Ch.niv>.7f||bruitT>0?CO(238,92,104,255):OR_);}
	else txt(253,etape==V_FUITE||etape==S_LITS||scene==SOUS||Sa.nuit?131:135,.66f,OR_,C_,0,etape==V_FUITE||etape==S_LITS||scene==SOUS||Sa.nuit?"Ton bruit":scene==EXAM?"L'examen":scene==RECEP?"La réception":scene==HALL?"Le hall":scene==DORT?"Le dortoir":scene==FORET?(ac[H].z<9?"L'orée":ac[H].x<-5&&ac[H].z>19?"Le hameau":ac[H].z>44?"La chapelle":"La forêt"):scene==ENTREE?"L'entrée":scene==CHAPELLE?"La chapelle":ac[ANGEL].z<5.2f?"Le couloir":ac[ANGEL].z<11.1f?"La cuisine":"La salle à manger");
	if(perf)txt(253,152,.5f,CO(140,255,170,255),C_,0,"%.0f images/s   CPU %.1f  GPU %.1f",ips,C3D_GetProcessingTime(),C3D_GetDrawingTime());
	if(scene==MAISON&&etape>E_TABLE){cadre(198,170,110,28,oeil?CO(120,60,20,255):CO(16,17,30,255),CO(255,170,90,255));txt(253,174,.72f,PALE,C_,0,oeil?"Y : fermer l'œil":"Y : ouvrir l'œil");}else if(etape==V_FUITE&&!D.on){cadre(198,170,110,28,CO(16,17,30,255),Ch.cail>0?CO(50,54,76,255):NC[NIKO]);txt(253,174,.70f,Ch.cail>0?CO(90,94,114,255):PALE,C_,0,"Y : une pierre");
		jauge();}
	else if(scene>=HALL&&H==BLUE&&!D.on){bool p=Sa.mur||Sa.jadis;cadre(198,170,110,28,Sa.jadis?CO(60,90,140,255):CO(16,17,30,255),p?NC[BLUE]:CO(50,54,76,255));txt(253,174,.70f,p?PALE:CO(90,94,114,255),C_,0,Sa.jadis?"Y : revenir":"Y : toucher");if(etape==S_LITS||scene==SOUS||Sa.nuit)jauge();}
	else if(scene>=RECEP&&!D.on){bool p=scene==ETAGE&&Et.saut<=0;cadre(198,172,53,28,Et.vise?CO(40,96,76,255):CO(16,17,30,255),p?CO(120,214,170,255):CO(50,54,76,255));txt(224,176,.62f,p?PALE:CO(90,94,114,255),C_,0,"Y saut");cadre(255,172,53,28,lampeN?CO(96,62,34,255):CO(16,17,30,255),OR_);txt(281,176,.62f,PALE,C_,0,"X lampe");}
	else txt(253,172,.6f,CO(150,156,176,255),C_,0,"START : pause");
	cadre(12,204,296,26,CO(16,17,30,255),CO(60,64,84,255));txt(160,208,.72f,PALE,C_,0,"%s",but());}

#ifndef SAUT
#define SAUT 6
#endif
#ifdef AUTOTEST
static bool chemin(float tx,float tz,float*ex,float*ez){            // plus court chemin sur une grille, en évitant l'Incomplet
	enum{L=110,HH=130};static u16 d[HH][L];static u16 f[HH*L];const float P=.4f,X0=-22,Z0=-1;int cx=(tx-X0)/P,cz=(tz-Z0)/P,px=(ac[H].x-X0)/P,pz=(ac[H].z-Z0)/P,a=0,b=0;
	static bool ok[HH][L];static int sc=-1;static int ou=-1;static int ni=-1;if(sc!=scene||ou!=ouverte||ni!=etape){ni=etape;sc=scene;ou=ouverte;for(int j=0;j<HH;j++)for(int i=0;i<L;i++)ok[j][i]=libre(X0+(i+.5f)*P,Z0+(j+.5f)*P)&&!(scene==SOUS&&surVerre(X0+(i+.5f)*P,Z0+(j+.5f)*P));}
	memset(d,0xff,sizeof d);d[cz][cx]=0;f[b++]=cz*L+cx;while(a<b){int q=f[a++],i=q%L,j=q/L;if(i==px&&j==pz)break;for(int k=0;k<4;k++){int u=i+(k==0)-(k==1),v=j+(k==2)-(k==3);if(u<0||v<0||u>=L||v>=HH||d[v][u]!=0xffff)continue;bool m=u==px&&v==pz;if(!m&&!ok[v][u])continue;if(!m&&scene>=HALL){bool g=false;for(int q=0;q<=CINQ;q++)if(q!=H&&ac[q].la&&hypotf(X0+(u+.5f)*P-ac[q].x,Z0+(v+.5f)*P-ac[q].z)<.62f)g=true;if(g)continue;}if(!m&&W.on&&(scene!=ETAGE||dVide()<5)&&hypotf(X0+(u+.5f)*P-ac[VIDE].x,Z0+(v+.5f)*P-ac[VIDE].z)<(scene==FORET?1.9f:1.7f))continue;d[v][u]=d[j][i]+1;f[b++]=v*L+u;}}
	if(d[pz][px]==0xffff)return false;int bi=px,bj=pz;for(int n=0;n<2;n++){int m=d[bj][bi],gi=bi,gj=bj;for(int k=0;k<4;k++){int u=bi+(k==0)-(k==1),v=bj+(k==2)-(k==3);if(u>=0&&v>=0&&u<L&&v<HH&&d[v][u]<m){m=d[v][u];gi=u;gj=v;}}bi=gi;bj=gj;if(n==0&&scene>=CHAPELLE)break;}
	*ex=X0+(bi+.5f)*P-ac[H].x;*ez=Z0+(bj+.5f)*P-ac[H].z;return true;}
#ifdef GLANE
static int rate_,cur_;
#endif
static float ordE(int e){return e==H_ET1?23.3f:e==H_ET2?23.6f:e;}
static void robot(void){
#ifdef PAISIBLE
	if(scene==ETAGE&&!Et.scn){W.on=false;ac[VIDE].x=0;ac[VIDE].z=32;Et.vu=0;Et.mode=false;}
#endif
	static float t;t+=1/30.f;                   // joue tout seul du début à la fin
	if(D.on){E.ok=D.plein&&D.a>=D.n+22;return;}
	if(etat==CROCHET){if(tEtat>1&&G.fin<=0){static float w;if(G.bon[G.cur]){if((w+=1/30.f)>.4f){w=0;gLache(G.cur);}}else gBouge(G.cur,G.h[G.cur]+.012f);}return;}
	robA=etat==POUSSE&&Sa.parle&&Sa.mt>1;
	if(etat==CODEG){if(tEtat>1&&etat==CODEG){static bool faux;if(!faux){faux=true;Gr.d[0]=0;grilleOK();}else if(Gr.non<=0){for(int i=0;i<3;i++)Gr.d[i]=chiffre(i);grilleOK();}}return;}
	if(etat==LETTRES){static float w;if(!Le.ph&&(w+=1/30.f)>.7f){w=0;static bool faux;for(int i=0;i<4;i++)if((Le.ch[i]==MOT[Le.n])==faux){faux=true;lettre(i);break;}}return;}
	if(etat==MAIN){static float w;if((w+=1/30.f)>.6f&&Mn.n<2-Mn.q){w=0;Mn.n++;Mn.t=0;Mn.p=1;}return;}
	if(etat!=JEU){E.ok=(etat==MENU&&tEtat>2.5f);return;}
#ifdef IMMOBILE
	if(etape>=C_NEF){static float w;if(chasseur()&&(w+=1/30.f)>6)bruitA(ac[H].x,ac[H].z,60);if(scene==CHAPELLE){ac[H].x=0;ac[H].z=8;}return;}
	ac[H].x=0;ac[H].z=prises?3:14;return;
#endif
	static struct{float x,z;int a,e;}P[]={{-1.9f,6.4f,0,0},{-2.2f,8.f,K_ELIOR+1,0},{-1.6f,8.6f,K_ASS+1,0},{-2,10.2f,0,0},{0,11.1f,0,0},{2.2f,11.9f,K_CINQ+1,0},{-1.6f,12.1f,0,0},{-1.75f,12.6f,K_DUO+1,0},{0,12.2f,K_TABLE+1,0},
		{0,11.1f,0,1},{-2.1f,10.2f,0,1},{-2.0f,7.0f,0,1},{0,6.4f,0,1},{-3.1f,6.3f,0,102},{-.6f,6.0f,0,103},{0,1.2f,K_ENTREE+1,2},
		{0,8,0,3},{0,12,0,3},{1.3f,12.6f,I_VEIL1+1,104},{0,14,0,4},{-7,18,0,4},{-10.5f,23,0,4},{-10.4f,28,0,4},{-14.2f,28.6f,0,4},{-15.1f,27.1f,I_P0+1,4},{-13.9f,29.4f,0,4},{-14.6f,30.8f,I_P2+1,4},{-12.8f,28.6f,0,4},{-10.9f,26.6f,I_PUITS+1,4},{-11.0f,24.4f,0,4},{-13.0f,24.4f,0,4},{-14.4f,23.1f,I_P1+1,4},{-14.4f,23.1f,I_P1+1,5},{-13,24.5f,0,6},{-10.4f,27,0,6},{-9.2f,33.6f,0,6},{-2,37.6f,0,6},{6,33.4f,0,6},{6.6f,30.4f,I_VEIL2+1,6},{9.4f,30.8f,I_CLOCHE+1,6},
		{8.5f,32,0,7},{13.6f,39.4f,0,7},{12.6f,45,0,7},{12,48.4f,I_GRILLE+1,7},{3.6f,1.25f,N_ARD1+1,9},{2.f,13.1f,N_BANC+1,9},{3.5f,15.2f,N_ARD2+1,9},{-3.5f,15.2f,N_PORTE+1,9},{0,14.42f,N_CARILLON+1,10},{1.4f,16.4f,0,11},{.8f,16.5f,N_CORDE+1,11},{0,6.5f,0,12},{5.3f,6.3f,900,14},{-1.7f,5.6f,A_NIKO+1,14},{-4.6f,3.2f,A_FIC+1,14},{-4.6f,7.3f,A_EXAM+1,14},{-4.6f,9.6f,A_FIC2+1,14},{0,11.2f,A_PORTE+1,15},{0,2.6f,0,16},{-3.7f,3.7f,900,17},{-3.4f,3.7f,A_LIT+1,17},{-1.9f,18.f,A_LIT+1,17},{-1.9f,18.f,A_LIT+1,17},{-5.2f,5.2f,B_TAB+1,19},{-5.2f,5.2f,900,19},{5.2f,8.4f,900,19},{-5.2f,11.6f,900,19},{2.6f,19.2f,B_GRILLE+1,19},{-.75f,1.4f,X_DRAP+1,20},{0,3.6f,X_CHAISE+1,20},{2.3f,4.6f,900,20},{-4.9f,9.f,900,21},{0,1.f,0,21},{-3.0f,7,R_CLES+1,23},{4.2f,2.9f,R_NIKO+1,23},{-3,5.6f,R_SONN+1,23},{-2,12.0f,R_ASC+1,23},{.9f,9.8f,R_ANGEL+1,23},{3.5f,12.2f,R_ESC+1,23},{0,0,805,27},{0,1.4f,T_ESC+1,27},{0,0,807,28},{0,1.4f,T_ESC+1,28},{0,0,801,24},{0,0,802,24},{0,0,803,24},{0,0,804,24},{0,32.2f,T_LIFT+1,25}};
	static int e;
#ifdef DEPART
	static bool dd;if(!dd){dd=true;while(ordE(P[e].e%100)<ordE(DEPART)||(P[e].e>=100&&P[e].e!=104))e++;}
#endif
	if(etape>=S_SOUS)while(e<(int)(sizeof P/sizeof*P)&&ordE(P[e].e)<ordE(etape))e++;
	if(e>=(int)(sizeof P/sizeof*P))return;int c=P[e].e;
	if(c==102){if(ac[VIDE].z<6.6f||W.i<2){}}
	if(c==103){if(!(ac[VIDE].z>9.5f)){return;}}
	if(scene==ETAGE){static float w;w+=1/30.f;                         // l'hôtel : il lit la carte, prend la clé, se cache, puis saute
		if(Et.scn==4){if(Et.t>4){E.oeil=true;}return;}if(Et.scn>=2)return;if(Sa.cache){if(w>3&&!Et.scn&&(dVide()>10.5f||(dVide()>7&&(ac[VIDE].z-ac[H].z)*(P[e].z-ac[H].z)<0)||Et.sait||w>30)){w=0;if(Et.sait||dVide()<3.9f)E.oeil=true;else E.ok=true;}return;}
		if(P[e].a==805){chW(cible,3.45f,1.2f,&P[e].x,&P[e].z);P[e].a=T_FOU+1;}if(P[e].a==807){chW(cible,1.0f,.95f,&P[e].x,&P[e].z);P[e].a=T_FOU+1;}
		if(P[e].a==801){chW(cible,-.45f,-1.5f,&P[e].x,&P[e].z);P[e].z+=chS(cible)*.87f;P[e].a=T_DYN+1;}if(P[e].a==802){chW(cible,2.8f,-1.55f,&P[e].x,&P[e].z);P[e].a=T_CLE+1;}if(P[e].a==803||P[e].a==804){chW(cible,2.6f,1.3f,&P[e].x,&P[e].z);P[e].a=T_DYN+1;}
		if(!Et.scn){if(Et.mode&&Et.saut<=0&&w>1.2f){w=0;camA=atan2f(ac[H].x-ac[VIDE].x,ac[H].z-ac[VIDE].z);E.oeil=true;}static bool la;if(!la&&dVide()>14&&w>3){la=true;camA=.3f;E.oeil=true;}
			if(W.on&&!Et.vise&&((dVide()<9.5f&&((ac[VIDE].z-ac[H].z)*(P[e].z-ac[H].z)>0||dVide()<6))||Et.mode)){float x,z,X=0,Z=0,m=1e9,ux,uz;for(int i=0;i<8;i++){chW(i,2.6f,1.3f,&x,&z);float d=hypotf(x-ac[H].x,z-ac[H].z)-.5f*hypotf(x-ac[VIDE].x,z-ac[VIDE].z)+.75f*fabsf(z-P[e].z);{float u=CHZ[i>>1]-chS(i)*1.5f-ac[H].z,vv=ac[VIDE].z-ac[H].z;if(u*vv>0&&fabsf(u)>fabsf(vv)-3.2f)d+=60;}if(d<m){m=d;X=x;Z=z;}}if(inter==T_DYN+1&&Et.act==2){E.ok=true;w=0;return;}if(chemin(X,Z,&ux,&uz)){float l=hypotf(ux,uz)+.001f;E.x=ux/l;E.z=uz/l;}return;}}if(Et.vise)return;}
	if(Sa.cache){static float w;if((w+=1/30.f)>5){w=0;E.ok=true;}return;}
	if(Sa.jadis){static float w;if((w+=1/30.f)>4){w=0;E.oeil=true;e++;}camA+=.02f;return;}
	if(etape==S_LITS&&(!Sa.parle||Sa.mt<.9f))return;if(etape==S_NIKO)E.court=true;
#ifdef GLANE
	if(etape>=F_BATTANT&&etape!=S_NIKO&&etape!=S_AVEUGLE&&etape!=V_FUITE&&etape!=S_CLE){static float w;if(souvP>=0&&inter==G_SOUV+1){E.ok=true;w=0;return;}float m=1e9,X=0,Z=0,ux,uz;for(int i=0;i<NSOUV;i++){float x,z;if(!souvOu(i,&x,&z)||rate_>>i&1)continue;float q=hypotf(x-ac[H].x,z-ac[H].z);if(q<m){m=q;X=x;Z=z;cur_=i;}}
		if(m<1e8){if((w+=1/30.f)>400){J("chose %d INACCESSIBLE",cur_);rate_|=1<<cur_;w=0;}if(chemin(X,Z,&ux,&uz)){float l=hypotf(ux,uz)+.001f;E.x=ux/l;E.z=uz/l;return;}if(scene<HALL||scene==ETAGE)return;}}
#endif
	float dx=P[e].x-ac[H].x,dz=P[e].z-ac[H].z,d=hypotf(dx,dz);if(d<.3f&&P[e].a==900){E.oeil=true;return;}
#ifdef GLANE
#define PARTOUT (scene==FORET)
#else
#define PARTOUT 0
#endif
	if(d>.25f&&(etape>=C_NEF||PARTOUT)){static float ux,uz;static int c2;static float arr;if(!(c2++%4)){if(d<.8f){ux=dx;uz=dz;}else if(!chemin(P[e].x,P[e].z,&ux,&uz)){ux=uz=0;}}float l=hypotf(ux,uz);if(l>.02f){E.x=ux/l;E.z=uz/l;}
		if(etape==V_FUITE){if(dVide()<6){E.x*=.62f;E.z*=.62f;}if(l<.02f&&(arr+=1/30.f)>9){arr=0;camA+=1.6f;E.oeil=true;}}
		if(fmodf(t,60)<.034f)J("robot vers %d, l %.2f d %.1f",e,l,d);return;}
	if(d>.25f){E.x=dx/d;E.z=dz/d;E.court=c==103||etape==E_COULOIR;float ux=ac[H].x-ac[VIDE].x,uz=ac[H].z-ac[VIDE].z,u=hypotf(ux,uz);if(scene==FORET&&W.on&&u<2.6f){E.x+=ux/u*1.6f*(2.6f-u);E.z+=uz/u*1.6f*(2.6f-u);float l=hypotf(E.x,E.z);if(l>1){E.x/=l;E.z/=l;}}
		static float px,pz,bl;if(fabsf(px-ac[H].x)+fabsf(pz-ac[H].z)<.004f)bl+=1/30.f;else bl=0;px=ac[H].x;pz=ac[H].z;if(bl>3){J("BLOQUE %d en %.2f %.2f vers %.1f %.1f",e,px,pz,P[e].x,P[e].z);bl=0;}}
	else if(!P[e].a)e++;else if(inter==P[e].a){E.ok=true;J("point %d ok t %.1f",e,t);e++;}else{static float q;if((q+=1/30.f)>2){J("PAS D'ACTION %d inter %d voulu %d",e,inter,P[e].a);q=0;if(P[e].a<=NI&&!dispo(P[e].a-1)){e++;return;}static int nb;if(++nb>4)J("FIN atteinte : BLOCAGE");}}
	if(etape==E_APRES&&e==10&&!oeil)E.oeil=true;}
#endif
static void menu(void){micFin();camFin();yeux=false;memset(&Sa,0,sizeof Sa);lampeQ=NIKO;memset(&Et,0,sizeof Et);sourd=oreilles=false;etape=0;clarte=clarteB=0;memset(ac,0,sizeof ac);scene=FORET;charge(1);H=NIKO;suit=lampeN=noir=oeil=false;ouverte=0;barr=0;W.on=false;lumi=lumiB=1;met(VIDE,.5f,13.4f,PI);flamme[0]=flamme[1]=0;va(MENU);}
static void demandeNom(void){                                      // clavier de la console
#ifndef AUTOTEST
	SwkbdState k;char b[28]="";swkbdInit(&k,SWKBD_TYPE_WESTERN,1,10);swkbdSetHintText(&k,"Son prénom");swkbdSetInitialText(&k,strcmp(nomC,"Personne")?nomC:"");swkbdSetValidation(&k,SWKBD_ANYTHING,0,0);swkbdInputText(&k,b,sizeof b);char*p=b;while(*p==' ')p++;int n=strlen(p);while(n&&p[n-1]==' ')p[--n]=0;for(char*q=p;*q;q++)if(*q=='|'||*q=='\n'||*q=='%')*q=' ';strcpy(nomC,*p?p:"Personne");
#else
	strcpy(nomC,"Nora");
#endif
	J("prenom %s",nomC);}
int main(void){
	osSetSpeedupEnable(true);gfxInitDefault();gfxSet3D(true);majInit();irrstInit();
#ifdef AUTOTEST
	jl=fopen("sdmc:/lastsense_test.txt","w");
#endif
	C3D_Init(0x100000);C2D_Init(1536);
	tG=C3D_RenderTargetCreate(240,400,GPU_RB_RGBA8,GPU_RB_DEPTH24_STENCIL8);tD=C3D_RenderTargetCreate(240,400,GPU_RB_RGBA8,GPU_RB_DEPTH24_STENCIL8);C3D_RenderTargetSetOutput(tG,GFX_TOP,GFX_LEFT,DTF);C3D_RenderTargetSetOutput(tD,GFX_TOP,GFX_RIGHT,DTF);tB=C2D_CreateScreenTarget(GFX_BOTTOM,GFX_LEFT);
	u32 t;void*sh=lire("scene.shbin",&t,false);dvlb=DVLB_ParseFile(sh,t);shaderProgramInit(&prog);shaderProgramSetVsh(&prog,&dvlb->DVLE[0]);
#define U(v,n) v=shaderInstanceGetUniformLocation(prog.vertexShader,n)
	U(uVp,"vp");U(uMdl,"mdl");U(uLdir,"ldir");U(uAmb,"amb");U(uDif,"dif");U(uLpos,"lpos");U(uLcol,"lcol");U(uTei,"teinte");U(uPlus,"plus");U(uFog,"fogp");
	modInit();FILE*f;
	textes=lire("textes.txt",NULL,false);f=majOuvrir("atlas.t3x");Tex3DS_Texture tx=Tex3DS_TextureImportStdio(f,&atlas,NULL,false);fclose(f);Tex3DS_TextureFree(tx);C3D_TexSetFilter(&atlas,GPU_NEAREST,GPU_NEAREST);
	{char p[256];police=C2D_FontLoad(majChemin("pixel.bcfnt",p,sizeof p));titreF=C2D_FontLoad(majChemin("cinzel.bcfnt",p,sizeof p));}tbuf=C2D_TextBufNew(4096);for(int i=0;i<2;i++)dyn[i]=linearAlloc(DYNMAX*sizeof(Som));
	for(int i=0;i<NA;i++)co[i]=corps(i);mCles=M("cles");mMontre=M("montre");mTorchon=M("torchon");mBatt=M("battant");mBal=M("balancier");mCiel=M("ciel");mDedans=M("dedans");mDrap=M("drap");mLis=M("lisiere");mCuisine=M("cuisine");mAss=M("assiette");mPile=M("pile");mVerre=M("verre");mCouv=M("couvert");mBout=M("bouteille");mLampe=M("lampe");mRepas=M("repas");mTarte=M("tarte");
	mFo=M("fo0");mBarr=M("barriere");mChap=M("chapelle");mPort=M("portique");mCloche=M("gcloche");mMart=M("marteau");mPorteS=M("porte_seule");mVeil=M("veilleuse");mFlam=M("flamme");mNef=M("nef");mVit=M("vitraux");mClo=M("clochet");mHall[0]=M("hall");mHall[1]=M("hall_p");mDort[0]=M("dort");mDort[1]=M("dort_p");mLitM[0]=M("lit");mLitM[1]=M("lit_p");mCorps[0]=M("corps");mCorps[1]=M("corps_p");mTeteM=M("mtete");mChaise=M("chaise");mSous[0]=M("sous");mSous[1]=M("sous_p");mExam[0]=M("exam");mExam[1]=M("exam_p");mAssis=M("assis_drap");co[VIDE].tete[3]=M("i_tetey");
	mRecep=M("recep");for(int i=0;i<4;i++){char b[8];snprintf(b,8,"etage%d",i);mEtage[i]=M(b);}mChambre=M("chambre");mArm=M("armoire");mArP[0]=M("arporte");mArP[1]=M("arported");mChariot=M("chariot");mCleA=M("cleasc");mCabine=M("cabine");mChf[0]=M("chf1");mChf[1]=M("chf2");mChf[2]=M("chf3");mAsP=M("asporte");
	phBuf=malloc(PHW*PHH*2);phVue=malloc(PHW*PHH*2);if(!C3D_TexInit(&photoT,256,256,GPU_RGB565)||!phVue){free(phBuf);phBuf=NULL;}else{C3D_TexSetFilter(&photoT,GPU_LINEAR,GPU_LINEAR);photoVide();}
	lieux();noeuds(0);sonInit();J("charge, son %d, lineaire libre %lu Ko",sonOK,(unsigned long)linearSpaceFree()/1024);sauvInit();litSauv();menu();
	u64 av=svcGetSystemTick();float micS=0;int micN=0;
	while(aptMainLoop()){
		u64 n=svcGetSystemTick();float dt=(n-av)/(float)SYSCLOCK_ARM11;av=n;sauvMaj();
#ifdef AUTOTEST
		if(mesN>0){mesM=fmaxf(mesM,dt);if(!--mesN)J("sauvegarde : image la plus longue %.0f ms",mesM*1000);}
#endif
		ips=lerp(ips,1/fmaxf(dt,.001f),.08f);dt=clampf(dt,.001f,.05f);entrees();if(hidKeysDown()&KEY_SELECT&&etat==JEU)perf=!perf;
#ifdef AUTOTEST
		dt=1/30.f;robot();{static int im;if(++im%90==0)J("im %d etat %d etape %d h %.1f %.1f vide %.1f %.1f d %.1f tri %d ips %.0f",im,etat,etape,ac[H].x,ac[H].z,ac[VIDE].x,ac[VIDE].z,dVide(),nTri,ips);}
#endif
		if((hidKeysHeld()&(KEY_START|KEY_SELECT|KEY_L|KEY_R))==(KEY_START|KEY_SELECT|KEY_L|KEY_R))break;
		if(etat!=PAUSE)temps+=dt;tEtat+=dt;if(toast>0)toast=fmaxf(0,toast-dt);else if(toast<0)toast=fminf(0,toast+dt);noirF=fmaxf(0,noirF-dt);tuto=fmaxf(0,tuto-dt);gres=fmaxf(0,gres-dt);bruitT=fmaxf(0,bruitT-dt);ecoute+=clampf(ecouteB-ecoute,-dt*1.6f,dt*1.1f);for(int i=0;i<4;i++)onde[i]=fmaxf(0,onde[i]-dt*.8f);for(int i=0;i<2;i++)flamme[i]=fmaxf(0,flamme[i]-dt*.02f);
		clarte+=clampf(clarteB-clarte,-dt,dt*.45f);if(cordeL>0)cordeL=fminf(1,cordeL+dt*1.6f);if(etape==V_FUITE)C.ang=.30f*sinf(temps*2.3f);
		lumi+=clampf(lumiB-lumi,-dt*6,dt*2);oeilK+=clampf((oeil?1:0)-oeilK,-dt*4,dt*4);Et.flash=fmaxf(0,Et.flash-dt*3.4f);if(Et.asc!=Et.ascB)Et.asc+=clampf(Et.ascB-Et.asc,-dt*.55f,dt*.55f);if(barr>0&&barr<1)barr=fminf(1,barr+dt*.24f);
		if(etat!=PAUSE){float a0=porteA;porteA+=clampf(porteB-porteA,-dt*1.6f,dt*.75f);if(a0>0&&porteA<=0)son(S_CLAQUE,.7f);if(scene<FORET){static int tic;int k=(int)temps;if(k!=tic){tic=k;float v=scene==ENTREE?.45f:.12f/(1+cam.z*.45f);sonP(k&1?S_TIC:S_TAC,v,v);}}
			if(etat!=TIRE&&etape!=V_FUITE){C.v+=(-C.ang*9.5f-C.v*.35f)*dt;C.ang+=C.v*dt;C.corde=fmaxf(0,C.corde-dt*2);}}
		murMaj(dt);bool mu=etat==FIN||noir||sourd||(etat==PRIS&&tEtat>1);volC[0]=mu?0:scene==CHAPELLE?.22f*(ecouteB>0?.1f:1):scene==FORET?(etat==TITRE?0:.75f)*(ecouteB>0?.06f:1):scene==ENTREE?.45f*clampf(porteA,0,1):0;volC[2]=mu||scene<HALL||etat==TITRE||etat==PASSE?0:Sa.jk>.5f?0:(scene==HALL?.20f:.85f)*Sa.ma;volC[3]=mu||scene<RECEP||Et.ferme||Et.scn||etape==H_CLE||etat==TITRE||etat==PASSE?0:scene==RECEP?.62f:Et.niv==1?.36f:Et.niv==2?.28f:.20f;volC[1]=mu||etat==TITRE?0:scene>=RECEP?.10f:scene>=HALL?.22f:scene>=FORET?0:ecouteB>0?.1f:lumi<.5f?.8f:.42f;if(sonOK)for(int i=0;i<NBCL;i++){volM[i]+=clampf(volC[i]-volM[i],-dt*(etat==PRIS||i==2?4:.8f),dt*(i==2?3:.8f));volume(i,volM[i],volM[i]);}
		u32 kd=hidKeysDown();touchPosition tp;hidTouchRead(&tp);
		switch(etat){
		case ZONES:if(tEtat>.2f){int m=zmaxS();if(kd&KEY_B){son(S_BIP,.5f);va(MENU);tEtat=2;break;}if(kd&KEY_DOWN&&zSel<m){zSel++;sonT(S_TAC,.35f,1.3f);}if(kd&KEY_UP&&zSel>0){zSel--;sonT(S_TAC,.35f,1.3f);}bool go=kd&(KEY_A|KEY_START);if(kd&KEY_TOUCH&&tp.py>=30&&tp.py<190){int k=(tp.py-30)/40;if(k<=m){zSel=k;go=true;}}if(go){son(S_BIP,.8f);commence(zSel);}}break;
		case MENU:if(tEtat>.6f&&(kd&KEY_Y)&&peutCont()&&zmaxS()>0){son(S_BIP,.8f);zSel=zmaxS();va(ZONES);break;}if(tEtat>.6f&&((kd&(KEY_A|KEY_START|KEY_X|KEY_TOUCH))||E.ok)){son(S_BIP,.8f);bool nv_=!peutCont()||(kd&KEY_X);
#ifdef AUTOTEST
				nv_=true;
#endif
#ifdef DEPART
				strcpy(nomC,"Nora");neuf();if(DEPART>=F_BATTANT)vus=1024;if(DEPART>=F_CHAPELLE)sonne=3;installe(DEPART);if(DEPART>=F_BATTANT&&DEPART<=F_CHAPELLE){ac[NIKO].x=DEPART==F_BATTANT?0:DEPART==F_PORTE?-13:8;ac[NIKO].z=DEPART==F_BATTANT?13:DEPART==F_PORTE?25:31;ac[BLUE].x=ac[NIKO].x;ac[BLUE].z=ac[NIKO].z-1;}if(DEPART<=F_CHAPELLE){rep_.x=ac[H].x;rep_.z=ac[H].z;}break;
#endif
				if(nv_){if(svOK)strcpy(nomC,sv.nom);micDebut();micS=0;micN=0;va(MICRO);}else reprend();}break;
		case MICRO:micLit();if(tEtat>.6f&&tEtat<3.4f){micS+=micNiv;micN++;}if(tEtat>4.4f){micSeuil=micN?micS/micN:0;J("bruit de la piece %.4f",micSeuil);micFin();va(NOMME);}break;
		case NOMME:if(tEtat>3.6f){demandeNom();av=svcGetSystemTick();neuf();va(NOIR);}break;
		case NOIR:if(tEtat>1.6f)installe(E_TABLE);break;
		case PASSE:if(tEtat>.5f)installe(dest);break;
		case CROCHET:tJeu+=dt;gMaj(dt,kd,tp);if(W.on){float dv=dVide();if(dv<7&&(tCoeur-=dt)<0){tCoeur=.9f;son(S_COEUR,.5f);}}break;
		case TIRE:tireMaj(dt,kd,tp);break;
		case CARILLON:tJeu+=dt;carMaj(dt,kd,tp);if(W.on&&etat==CARILLON){float dv=dVide();if(dv<7&&(tCoeur-=dt)<0){tCoeur=.9f;son(S_COEUR,.5f);}}break;
		case POUSSE:tJeu+=dt;pousMaj(dt,kd);if(W.on&&etat==POUSSE&&dVide()<9&&(tCoeur-=dt)<0){tCoeur=.8f;son(S_COEUR,.6f);}break;
		case CODEG:tJeu+=dt;grilleMaj(dt,kd,tp);if(W.on&&etat==CODEG&&dVide()<9&&(tCoeur-=dt)<0){tCoeur=.8f;son(S_COEUR,.6f);}break;
		case LETTRES:tJeu+=dt;lettresMaj(dt,kd,tp);break;
		case MAIN:tJeu+=dt;mainMaj(dt,kd);break;
		case PRIS:{static bool s;if(tEtat<.06f)s=false;if(!s){s=true;son(S_PRISE,1);}if(tEtat>4.8f)reprise();}break;
		case SILENCE:{micLit();float s=fmaxf(.035f,micSeuil*4);if(tEtat>.8f&&tEtat<11&&micNiv>s){if(!Z.bruit)J("bruit %.3f",micNiv);Z.bruit=true;bruitT=1.2f;}
			static const struct{float t;int s;float g,d;}Q[]={{1.2f,S_PAS,.5f,.2f},{2.0f,S_PAS,.5f,.3f},{2.8f,S_PAS,.5f,.42f},{3.5f,S_CHOC,.45f,.6f},{5.4f,S_PAS,.45f,.42f},{6.2f,S_PAS,.42f,.28f},{7.0f,S_PAS,.5f,.18f},{7.7f,S_CHOC,.75f,.2f},{9.6f,S_PAS,.65f,.3f},{10.4f,S_PAS,.85f,.5f}};if(Z.k<10&&tEtat>Q[Z.k].t){sonP(Q[Z.k].s,Q[Z.k].g,Q[Z.k].d);Z.k++;}
			if(tEtat>12.6f){micFin();noirF=1.2f;va(JEU);dlg(Z.bruit?"bruit":"apres",finApres);}}break;
		case TITRE:{static bool s;if(tEtat<.1f)s=false;if(tEtat>1.2f&&!s){s=true;son(S_GCLOCHE,.8f);}if(tEtat>8.4f){noir=false;if(etape==F_DEP||etape==S_HALL||etape==H_REC)installe(etape);else{va(FIN);J("FIN atteinte t %.0f prises %d",tJeu,prises);}}}break;
		case JEU:tJeu+=dt;if(D.on){dlgMaj(dt);if(E.ok&&etat==JEU)dlgSuite();}else{majVide(dt);majLibre(dt);}if(etat==JEU&&!D.on&&E.pause)va(PAUSE);break;
		case FIN:if(tEtat>2.5f&&(kd&(KEY_A|KEY_START|KEY_TOUCH))){litSauv();menu();}break;
		case PAUSE:if(kd&KEY_START&&tEtat>.05f)va(JEU);else if(kd&KEY_SELECT){litSauv();menu();}break;}
		if(etat==CROCHET||etat==TIRE||etat==CARILLON||etat==POUSSE||etat==CODEG)majVide(dt);
		if(etat!=PAUSE&&etat!=PRIS&&etat!=FIN)for(int i=0;i<NA;i++)majActeur(i,dt);
		majCam(dt);secoue(dt);prepDyn();float sl=osGet3DSliderState(),iod=sl*.10f;C2D_TextBufClear(tbuf);
#ifdef AUTOTEST
		{static int sa;if(++sa%(etat==PRIS||oeil||SAUT==1?1:SAUT))continue;}
#endif
		nTri=0;C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
		for(int o=0;o<(sl>0?2:1);o++){C3D_RenderTarget*c=o?tD:tG;C3D_RenderTargetClear(c,C3D_CLEAR_ALL,scene>=HALL?Sa.jk>.5f?0xF2E8D6FF:Sa.nuitK>.02f&&!D.on?0x000000FF:0x0B1114FF:scene==MAISON?0x0E1724FF:0x0E141CFF,0);C3D_FrameDrawOn(c);if(etat!=NOIR&&etat!=FIN&&etat!=TITRE&&etat!=NOMME&&!noir&&!(etat==PRIS&&tEtat>1.3f))scene3D(o?iod:-iod);C2D_Prepare();C2D_SceneTarget(c);haut2D();C2D_Flush();}
		C2D_Prepare();C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_SRC_ALPHA,GPU_ONE_MINUS_SRC_ALPHA,GPU_SRC_ALPHA,GPU_ONE_MINUS_SRC_ALPHA);bas2D();C3D_FrameEnd(0);}
	camFin();sauvFerme();micFin();if(sonOK)ndspExit();irrstExit();C2D_Fini();C3D_Fini();romfsExit();gfxExit();return 0;}
