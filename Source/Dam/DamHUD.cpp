#include "Dam.h"
#include "DamPalette.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
void ADamHUD::DrawHUD()
{
 Super::DrawHUD();
 auto* G=GetWorld()->GetAuthGameMode<ADamMode>();auto* H=Cast<ADamHero>(GetOwningPawn());
 if(!Canvas||!G||!H)return;
 const float W=Canvas->SizeX, B=Canvas->SizeY, U=FMath::Min(W/1280.f,B/720.f);
 const float X=W/U, Y=B/U;
 const FLinearColor Panel(.006f,.016f,.035f,.91f);
 auto Box=[&](float L,float T,float A,float D,FLinearColor C){DrawRect(C,L*U,T*U,A*U,D*U);};
 auto Label=[&](FString T,float L,float Top,FLinearColor C,float S=1.3f,bool Center=false){
  float TW=0,TH=0;
  if(Center)GetTextSize(T,TW,TH,nullptr,S*U);
  DrawText(T,C,L*U-TW*.5f,Top*U,nullptr,S*U);
 };
 const bool Paused=UGameplayStatics::IsGamePaused(this);
 const float Mid=X/2;
 if(H->Grace>0)Box(0,0,X,Y,FLinearColor(1,.02f,0,.12f*H->Grace));
 Box(24,22,295,75,Panel);Box(24,22,4,75,Lime);
 Label(TEXT("ЗДОРОВЬЕ"),44,33,Snow);
 Label(FString::Printf(TEXT("%.0f / %.0f"),H->Life,G->Rules.Life),212,33,Lime);
 Box(44,68,254,10,Slate);
 Box(44,68,254*H->Life/G->Rules.Life,10,H->Grace>0?Coral:Lime);
 for(int j=1;j<10;j++)Box(44+j*25.4f,68,2,10,Ink);
 Box(Mid-157,22,314,75,Panel);
 Label(FString::Printf(TEXT("ШЛЮЗ  %02d / %02d      РИСК  %d"),G->Room,G->Total,G->Rank),Mid,33,Snow,1.35f,true);
 for(int i=0;i<G->Total;i++){
  float Step=276.f/G->Total;
  Box(Mid-138+i*Step,68,Step-4,9,i==G->Room-1?Gold:i<G->Room?Cyan:Slate);
 }
 Box(X-356,22,332,75,Panel);
 if(G->IsFinal())Label(TEXT("Коснись кристалла"),X-190,45,Gold,1.6f,true);
 else{
  Label(TEXT("−    Такой же риск"),X-338,31,Cyan);
  Label(TEXT("+    Выше риск и аптечка"),X-338,60,Gold);
 }
 float Top=110;
 auto Effect=[&](float Time,FString Name,FLinearColor C){
  if(Time<=0)return;
  Box(24,Top,278,34,Panel);
  Label(FString::Printf(TEXT("%s   %.1f с"),*Name,Time),37,Top+6,C,1.2f);
  Top+=39;
 };
 Effect(H->Slow,TEXT("Медленные пилы"),Cyan);
 Effect(H->Shield,TEXT("Защита от шипов"),Gold);
 Effect(H->Mud,TEXT("Замедление"),Coral);
 if(H->MessageTime>0){
  Box(Mid-180,Y-139,360,43,Panel);
  Label(H->Message,Mid,Y-130,H->MessageColor,1.4f,true);
 }
 Box(24,Y-70,X-48,46,Panel);
 Label(TEXT("WASD   Ходьба       Пробел   Прыжок       ЛКМ   Удар"),43,Y-58,Snow,1.2f);
 Label(TEXT("P   Пауза и помощь       R   Заново"),X-361,Y-58,Cyan,1.2f);
 if(G->End||Paused){
  Box(0,0,X,Y,FLinearColor(.003f,.009f,.018f,.82f));
  float T=Y*.5f-186;
  Box(Mid-336,T,672,372,Panel);Box(Mid-336,T,672,4,Gold);
  Label(Paused?TEXT("ПАУЗА"):G->Won?TEXT("ПЛОТИНА СПАСЕНА"):TEXT("ЗАБЕГ ОКОНЧЕН"),Mid,T+35,Paused?Snow:G->Won?Lime:Coral,2.4f,true);
  if(Paused){
   Label(TEXT("Голубая сфера замедляет пилы"),Mid,T+112,Cyan,1.4f,true);
   Label(TEXT("Золотой куб защищает от шипов"),Mid,T+149,Gold,1.4f,true);
   Label(TEXT("Фиолетовый куб замедляет тебя"),Mid,T+186,FLinearColor(.85f,.36f,1),1.4f,true);
   Label(TEXT("Белый куб даёт случайный эффект"),Mid,T+223,Snow,1.4f,true);
   Label(TEXT("Разбивай деревянные ящики, чтобы найти бонус"),Mid,T+260,Snow,1.25f,true);
  }else{
   Label(FString::Printf(TEXT("Шлюз %d/%d      Риск %d      Время %02d:%02d"),G->Room,G->Total,G->Rank,int(G->RunTime)/60,int(G->RunTime)%60),Mid,T+105,Snow,1.42f,true);
   Label(FString::Printf(TEXT("Без урона  %d      Разбито ящиков  %d"),G->Clean,G->Broken),Mid,T+155,Cyan,1.36f,true);
   if(G->Won){
    Label(FString::Printf(TEXT("%d очков     %s  %d"),G->Score(),G->Record?TEXT("Новый рекорд"):TEXT("Рекорд"),G->Best),Mid,T+219,Gold,1.63f,true);
   }else Label(TEXT("Попробуй снова или выбери другой маршрут"),Mid,T+219,Coral,1.3f,true);
  }
  Label(Paused?TEXT("P   Продолжить"):TEXT("T   Повторить маршрут       R   Новый забег"),Mid,T+311,Snow,1.35f,true);
 }
}
