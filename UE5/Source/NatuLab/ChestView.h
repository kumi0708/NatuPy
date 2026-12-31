#pragma once
#include "ProceduralMeshComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInterface.h"
#include "Jersey.h"
#include "TextileMotion.h"

struct FChestView
{
 UProceduralMeshComponent* Mesh=nullptr;
 TUniquePtr<FJersey> Cloth;
 ACameraActor* Camera=nullptr;
 void Init(UWorld* World,APlayerController* PC)
 {
  Camera=World->SpawnActor<ACameraActor>(FVector(-155,-12,1),FRotator::ZeroRotator);
  auto* Lens=Camera->GetCameraComponent();
  Lens->bConstrainAspectRatio=false;
  Lens->SetFieldOfView(30);
  auto& PP=Lens->PostProcessSettings;
  PP.bOverride_AutoExposureMethod=true;
  PP.AutoExposureMethod=AEM_Manual;
  PP.bOverride_AutoExposureApplyPhysicalCameraExposure=true;
  PP.AutoExposureApplyPhysicalCameraExposure=false;
  PP.bOverride_AutoExposureBias=true;
  PP.AutoExposureBias=0;
  PC->SetViewTarget(Camera);
  auto* Rig=World->SpawnActor<AActor>();
  Mesh=NewObject<UProceduralMeshComponent>(Rig);
  Rig->SetRootComponent(Mesh);
  Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Mesh->RegisterComponent();
  Mesh->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Studio/M_Knit.M_Knit")));
  Mesh->SetMaterial(1,Mesh->GetMaterial(0));
  Mesh->CreateMeshSection_LinearColor(1,{{60,-110,-90},{60,110,-90},{60,110,90},{60,-110,90}},
   {0,1,2,2,3,0},{},{{-2,-1.7},{2,-1.7},{2,1.7},{-2,1.7}},
   {FLinearColor::Red,FLinearColor::Red,FLinearColor::Red,FLinearColor::Red},{},false,false);
  auto Light=[&](FVector P,FLinearColor Color,float Intensity){
   auto* L=NewObject<UPointLightComponent>(Rig);
   L->SetMobility(EComponentMobility::Movable);
   L->SetWorldLocation(P);
   L->SetLightColor(Color);
   L->bUseInverseSquaredFalloff=false;
   L->SetAttenuationRadius(100);
   L->SetIntensity(Intensity);
   L->SetCastShadows(false);
   L->RegisterComponent();
  };
  Light({-28,-19,30},{1,.89f,.77f},7);
  Light({-26,-8,-18},{.75f,.89f,1},3.8f);
  Light({-23,25,13},{.55f,.8f,1},7);
  Light({8,22,16},{.3f,1,1},12);
 }
 static constexpr int W=224,H=88;
 struct FWeight {int K;double Value;};
 struct FNode {int Begin,End;double Slip,Height;};
 TArray<FWeight> Weights;
 TArray<FNode> Nodes;
 TArray<FVector> Base;
 TArray<FVector2D> UV;
 TArray<int32> Tri;
 FTextileMotion Motion;
 int Style=0;
 static double Smooth(double V,double A,double B){return FMath::SmoothStep(A,B,V);}
 static double Sq(double X){return X*X;}
 void Bind(const double* Rest,int Count,int Id,double Volume,bool Loop)
 {
  Style=Id;
  Motion.Prepare(Rest,Count,Id,Loop);
  Cloth.Reset();
  Base.Reset(); UV.Reset(); Tri.Reset(); Weights.Reset(); Nodes.Reset();
  const double Size=pow(Volume/400.,.34);
  constexpr double Lift[]={.067,.052,.065,.063},Centers[]={.003,.006,-.002,-.009};
  constexpr double Slip[]={.47,.21,.55,.78},Height[]={.0029,.0018,.0031,.0038};
  for(int j=0;j<=H;++j) for(int i=0;i<W;++i)
  {
   double a=(double(i)/W-.5)*2*UE_DOUBLE_PI,h=double(j)/H,c=cos(a);
   double front=Smooth(c,0,.75),cup=exp(-Sq((fabs(a)-.68)/.48)),u=fabs(a)*.145;
   const double top[]={.004+.043*front+.045*cup-.023*exp(-Sq(u/.029))+.0014*cos(310*u),
    .032+.061*front+.016*cup,-.024+.041*front+.086*exp(-Sq((fabs(a)-.63)/.47)),.064+.027*front};
   const double bottom[]={-.079-.007*cup,-.104,-.045-.028*front-.006*cup,-.107};
   double y=FMath::Lerp(bottom[Id],top[Id],h),rib=1-Smooth(y,-.075,-.04);
   double rim=FMath::Min(h,1-h)*(top[Id]-bottom[Id]);
   double trim=.0018*exp(-Sq((rim-.003)/.0025))+(Id==1?.0013:0)*exp(-Sq((y+.074)/.002));
   double x=(.148-.013*rib+.004*(Size-1)+trim)*sin(a);
   double d=Sq((sqrt(x*x+.00024)-.079)/(.068*pow(Size,.23)))+Sq((y-Centers[Id])/(y>Centers[Id]?.088:.063));
   double bulge=Lift[Id]*Size*exp(-.91*d-.155*d*d)*Smooth(c,0,.52)*Smooth(y,-.084,-.026);
   double gather=Id==2?.0024*cos(550*y+42*u)*exp(-u/.023):0;
   double wrinkles=Id==3?.0017*sin(161*y+19*a+sin(39*u))*Smooth(fabs(a),.58,1.5):0;
   double bridge=Id==1?.016*exp(-Sq(x/.062)-Sq(y/.074))*front:0;
   double z=-.036+(.097-.01*rib+trim+wrinkles)*c+bulge+bridge+gather;
   Base.Emplace(x,y,z);
   double t=Id==1?(y<-.074?y:-.074+.178*(y+.074)/(top[Id]+.074)):.208*h-.104;
   UV.Emplace(a*.145,t);
   double fade=Smooth(c,0,.52)*Smooth(y,-.094,-.03)*(1-.65*Smooth(y,.042,.109));
   int Begin=Weights.Num();
   double Sum=0;
   if(fade>0) for(int k=0;k<114;k+=3)
   {
    double Dist=Sq(x-Rest[k])+Sq(y-Rest[k+1])+Sq(z-Rest[k+2]);
    if(Dist>=.012) continue;
    double f=exp(-Dist/.00155)*(x*Rest[k]<0?1-.94*Smooth(fabs(x),.002,.034):1)*(1-Smooth(Dist,.008,.012));
    if(f>0){Weights.Add(FWeight{k,f}); Sum+=f;}
   }
   for(int n=Begin;n<Weights.Num();++n) Weights[n].Value*=fade/Sum;
   double Free=Smooth(rim,.003,.031)*Smooth(y,-.081,-.036);
   double Line=Id==0?fabs(sqrt(Sq((u-.088)*.85)+Sq(t-.023))-.089):Id==1?fabs(u-.158+.036*cos(17*(t+.025))):Id==2?fabs(u-.008):1.;
   double Edge=Smooth(FMath::Min(j,H-j),3,10)*(1-Smooth(u,.205,.258));
   double Seam=.45+.55*FMath::Max3(Smooth(u,.071,.172),1-Smooth(u,.01,.062),Smooth(fabs(y),.015,.06));
   Nodes.Add(FNode{Begin,Weights.Num(),Free*Slip[Id]*(.5+.5*Smooth(u,.02,.135)),
    Height[Id]*Edge*Seam*(Id==1?Smooth(y,-.079,-.054):1)*(.22+.78*Smooth(Line,.001,.009))});
   if(j<H)
   {
    int K=j*W+i,B=j*W+(i+1)%W;
    Tri.Append({K,B,K+W,B,B+W,K+W});
   }
  }
 }
 void Update(const double* D,const double* Lag,double Dt,double Angle,double Zoom,double Aspect)
 {
  if(!Base.Num()) return;
  const double Span=75*FMath::Max(1.,Aspect*.6)/Zoom;
  Camera->GetCameraComponent()->SetFieldOfView(2*FMath::RadiansToDegrees(atan(Span/310)));
  Camera->SetActorLocation(FVector(-155,-11./Zoom,0));
  TArray<FVector> V=Base,N;
  TArray<FLinearColor> Paint;
  TArray<FVector2D> Tex=UV;
  TArray<int32> Index=Tri;
  for(int k=0;k<V.Num();k++)
  {
   const auto& Node=Nodes[k];
   for(int w=Node.Begin;w<Node.End;w++)
   {
    int p=Weights[w].K;
    V[k]+=Weights[w].Value*FVector(D[p]+Node.Slip*Lag[p],D[p+1]+Node.Slip*Lag[p+1],D[p+2]+.32*Node.Slip*Lag[p+2]);
   }
   if(k>=W) V[k].Y=FMath::Max(V[k].Y,V[k-W].Y+.22*(Base[k].Y-Base[k-W].Y));
  }
  // Leave the measured trajectory intact. Chaos contributes small secondary motion.
  if(!Cloth) Cloth=MakeUnique<FJersey>(W/4,H/4);
  Cloth->Simulate(V,Dt,D[116],D[114],D[115]);
  constexpr double Tension[]={.026,.050,.018,.006},Contract[]={.19,.28,.22,.13},Period[]={.022,.028,.020,.026};
  TArray<FVector> SmoothV=V;
  for(int k=0;k<V.Num();k++)
  {
   double Pull=0,Offset=0;
   if(Nodes[k].Height>0)
   {
    auto Ratio=[&](int B){return (SmoothV[k+B]-SmoothV[k-B]).Size()/FMath::Max(1.e-9,(Base[k+B]-Base[k-B]).Size());};
    double ex=Ratio(2)-1,ey=Ratio(3*W)-1,Shear=Ratio(2+3*W)-Ratio(2-3*W);
    double sx=Smooth(-ex-Contract[Style]*ey,Tension[Style],.235);
    double sy=Smooth(-ey-Contract[Style]*ex,Tension[Style],.29);
    Pull=Smooth(FMath::Max(ex,ey),.01,.44);
    double u=UV[k].X,y=Base[k].Y,s=fabs(u),w=UE_DOUBLE_PI*2/Period[Style];
    double v=w*(y+.023*cos(s*23)+.003*sin(46*u+29*y))+1.3*Shear;
    double h=w*(s+.29*y+.006*sin(49*y+12*u))-.94*Shear;
    Offset=Nodes[k].Height*(sy*(sin(v)+.23*sin(2*v+.5))+sx*(.75*sin(h)+.18*cos(2*h))+
     .38*Smooth(fabs(Shear),.035,.35)*sin(.77*v+.58*h))*(1-.47*Pull);
    V[k]+=Offset*((SmoothV[k+1]-SmoothV[k-1])^(SmoothV[k+W]-SmoothV[k-W])).GetSafeNormal();
   }
   Paint.Emplace(Style*.2f,float(Pull),float(FMath::Clamp(.5+155*Offset,0.,1.)),1.f);
  }
  // Positive Three.js yaw sends the front towards +X in the viewer.
  const FQuat Q(FVector::UpVector,Angle+.12-D[116]);
  auto World=[&](FVector P){return Q.RotateVector(FVector(-P.Z,P.X,P.Y)*100);};
  for(int j=0;j<=H;j++) for(int i=0;i<W;i++)
  {
   auto U=V[j*W+(i+1)%W]-V[j*W+(i+W-1)%W];
   auto T=V[FMath::Min(H,j+1)*W+i]-V[FMath::Max(0,j-1)*W+i];
   N.Add(World(U^T).GetSafeNormal());
  }
  if(Style==0)
  {
   int K=(H-7)*W+W/2;
   FVector X=(V[K+3]-V[K-3]).GetSafeNormal(),Y=FVector::UpVector^X,Z=X^Y;
   FVector Center=V[K]+Z*.005;
   auto Patch=[&](int Nu,int Nv,auto Eval){
    int Start=V.Num();
    for(int j=0;j<=Nv;j++) for(int i=0;i<=Nu;i++)
    {
     double u=double(i)/Nu,v=double(j)/Nv;
     FVector P=Eval(u,v);
     auto Local=[&](FVector B){return B.X*X+B.Y*Y+B.Z*Z;};
     V.Add(Center+Local(P));
     FVector Normal=((Eval(u+.001,v)-P)^(Eval(u,v+.001)-P)).GetSafeNormal(1.e-24);
     if(Normal.Z<0) Normal*=-1;
     N.Add(World(Local(Normal)).GetSafeNormal());
     Tex.Emplace(u,v); Paint.Emplace(.8f,0,.5f,1);
     int A=Start+j*(Nu+1)+i;
     if(i<Nu && j<Nv) Index.Append({A,A+1,A+Nu+1,A+1,A+Nu+2,A+Nu+1});
    }
   };
   for(int Sign:{-1,1})
   {
    Patch(32,4,[&](double u,double v){
     double t=u*2*UE_DOUBLE_PI,r=(1-cos(t))*.5;
     return FVector(Sign*.018*r,.005*r+(v-.5)*(.004+.008*r),.004*sin(t)+.005*r);
    });
    Patch(4,16,[&](double u,double v){
     return FVector(Sign*.001,0,.003)+FQuat(FVector::UpVector,Sign*.58).RotateVector(
      FVector(.005*(u-.5),-.019*v,v*v*(.0035+Sign*.00065+.24*(Lag[22]+Lag[79]))+.001*sin(5*v)));
    });
   }
   Patch(18,12,[](double u,double v){
    double A=2*UE_DOUBLE_PI*u,B=UE_DOUBLE_PI*(v-.5);
    return FVector(.0035*cos(A)*cos(B),.0045*sin(B),.0045*sin(A)*cos(B)+.003);
   });
  }
  for(auto& P:V) P=World(P);
  if(LastStyle!=Style)
  {
   Mesh->CreateMeshSection_LinearColor(0,V,Index,N,Tex,Paint,{},false,false);
   LastStyle=Style;
  }
  else Mesh->UpdateMeshSection_LinearColor(0,V,N,Tex,Paint,{},false);
 }
 int LastStyle=-1;
};
