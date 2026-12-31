#pragma once
// Periodic Hermite sampling and damped fabric response, following viewer/knit.js.
// CSV takes the same spring model with the actual interval and no loop warm-up.
struct FTextileMotion
{
 TArray<double> Lag;
 static double Slope(double A,double B){return A*B>0?2*A*B/(A+B):0;}
 static double Cubic(double A,double B,double C,double D,double T)
 {
  return B+(C-B)*T*T*(3-2*T)+T*(1-T)*((1-T)*Slope(B-A,C-B)-T*Slope(C-B,D-C));
 }
 void Prepare(const double* Data,int Count,int Style,bool Loop)
 {
  constexpr double Hz[]={6.8,9.7,5.9,4.8},Damping[]={.63,.82,.59,.55};
  double X[114],Speed[114]={};
  FMemory::Memcpy(X,Data+115,sizeof(X));
  Lag.SetNumZeroed(Count*114);
  for(int Pass=0;Pass<(Loop?5:1);Pass++)
  for(int i=0;i<Count-(Loop?0:1);i++)
  {
   const int Next=(i+1)%Count;
   const double Interval=Loop?1./60:Data[114+118*Next]-Data[114+118*i];
   const int Steps=Loop?6:FMath::Clamp(FMath::CeilToInt(360*FMath::Min(Interval,1.)),1,360);
   const double Dt=FMath::Min(Interval,1.)/Steps;
   for(int k=0;k<114;++k)
   {
    const double* P=Data+115+k;
    double W=UE_DOUBLE_PI*2*Hz[Style]*(k%3==0?.94:k%3==1?1.:1.25);
    for(int j=0;j<Steps;++j)
    {
     double T=(j+.5)/Steps;
     double Target=Loop?Cubic(P[118*((i+Count-1)%Count)],P[118*i],P[118*Next],P[118*((i+2)%Count)],T):FMath::Lerp(P[118*i],P[118*Next],T);
     Speed[k]+=Dt*(W*W*(Target-X[k])-2*Damping[Style]*W*Speed[k]);
     X[k]+=Speed[k]*Dt;
    }
    Lag[Next*114+k]=.012*tanh((X[k]-P[Next*118])/.012);
   }
  }
 }
 void Sample(const double* Data,int Count,int Frame,double T,bool Loop,double* D,double* Delay) const
 {
  const int A=(Frame+Count-1)%Count,C=(Frame+1)%Count,E=(Frame+2)%Count;
  for(int k=0;k<117;k++)
  {
   const double* P=Data+115+k;
   D[k]=Loop?Cubic(P[118*A],P[118*Frame],P[118*C],P[118*E],T):FMath::Lerp(P[118*Frame],P[118*C],T);
   if(k<114)
    Delay[k]=Loop?Cubic(Lag[A*114+k],Lag[Frame*114+k],Lag[C*114+k],Lag[E*114+k],T):FMath::Lerp(Lag[Frame*114+k],Lag[C*114+k],T);
  }
 }
};
