#include "Dam.h"
#include "Misc/ConfigCacheIni.h"
#include "Sound/SoundWave.h"
#include "TimerManager.h"
#include "Engine/GameViewportClient.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InputComponent.h"
#include "Engine/Canvas.h"
#include "Engine/StaticMesh.h"
#include "Engine/DirectionalLight.h"
#include "Components/LightComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/Material.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl,Dam,"Dam");
using K=ERelic;
static ADamMode* Mode(AActor* A){return A->GetWorld()->GetAuthGameMode<ADamMode>();}
static ADamHero* Hero(AActor* A){return Cast<ADamHero>(UGameplayStatics::GetPlayerPawn(A,0));}
#include "DamPalette.h"


// Short original cues, imported as SoundWave assets.
static void Cue(AActor* Owner,const TCHAR* Id)
{
 if(!FApp::CanEverRender()||FParse::Param(FCommandLine::Get(),TEXT("nosound")))return;
 FString Path=FString::Printf(TEXT("/Game/Dam/Audio/%s.%s"),Id,Id);
 if(auto* Wave=LoadObject<USoundWave>(nullptr,*Path))UGameplayStatics::PlaySound2D(Owner,Wave,.65f);
}
// Dimensions are in centimetres. Only structural pieces block the capsule.
static UStaticMeshComponent* Part(AActor* A,FVector P,FVector D,FLinearColor Color,const TCHAR* Shape=TEXT("Cube"),bool Solid=false)
{
 auto* C=NewObject<UStaticMeshComponent>(A);
 C->SetupAttachment(A->GetRootComponent());
 C->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"),Shape,Shape)));
 C->SetRelativeLocation(P);
 C->SetRelativeScale3D(D/100);
 C->SetCollisionEnabled(Solid?ECollisionEnabled::QueryAndPhysics:ECollisionEnabled::NoCollision);
 C->SetGenerateOverlapEvents(false);
 C->SetCanEverAffectNavigation(false);
 C->RegisterComponent();
 auto* Surface=LoadObject<UMaterial>(nullptr,TEXT("/Game/Dam/M_Dam.M_Dam"));
 if(auto* M=C->CreateDynamicMaterialInstance(0,Surface)) M->SetVectorParameterValue(TEXT("Color"),Color);
 return C;
}
ADamHero::ADamHero()
{
 PrimaryActorTick.bCanEverTick=true;
 bUseControllerRotationYaw=true;
 Arm=CreateDefaultSubobject<USpringArmComponent>(TEXT("Boom"));
 Arm->SetupAttachment(RootComponent);
 Arm->TargetArmLength=490;
 Arm->TargetOffset=FVector(0,0,95);
 Arm->bUsePawnControlRotation=true;
 Arm->bDoCollisionTest=true;
 auto* Cam=CreateDefaultSubobject<UCameraComponent>(TEXT("View"));
 Cam->SetupAttachment(Arm);
}
void ADamHero::SetupPlayerInputComponent(UInputComponent* I)
{
 Super::SetupPlayerInputComponent(I);
 I->BindAxis("RunX",this,&ADamHero::Forward);
 I->BindAxis("RunY",this,&ADamHero::Side);
 I->BindAxis("YawInput",this,&ADamHero::Turn);
 I->BindAxis("PitchInput",this,&ADamHero::Look);
 I->BindKey(EKeys::SpaceBar,IE_Pressed,this,&ACharacter::Jump);
 I->BindKey(EKeys::SpaceBar,IE_Released,this,&ACharacter::StopJumping);
 I->BindKey(EKeys::LeftMouseButton,IE_Pressed,this,&ADamHero::Strike);
 I->BindKey(EKeys::P,IE_Pressed,this,&ADamHero::TogglePause).bExecuteWhenPaused=true;
 I->BindKey(EKeys::T,IE_Pressed,this,&ADamHero::ReplayRun).bExecuteWhenPaused=true;
 I->BindKey(EKeys::R,IE_Pressed,this,&ADamHero::RestartRun).bExecuteWhenPaused=true;
}
void ADamHero::Forward(float V){if(Mode(this)&&!Mode(this)->End)AddMovementInput(GetActorForwardVector(),V);}
void ADamHero::Side(float V){if(Mode(this)&&!Mode(this)->End)AddMovementInput(GetActorRightVector(),V);}
void ADamHero::Turn(float V){AddControllerYawInput(V);}
void ADamHero::Look(float V){AddControllerPitchInput(V);}
void ADamHero::RestartRun(){UGameplayStatics::OpenLevel(this,FName(*UGameplayStatics::GetCurrentLevelName(this)));}
void ADamHero::ReplayRun()
{
 auto* G=Mode(this);
 if(!G||!G->End)return;
 UGameplayStatics::OpenLevel(this,FName(TEXT("/Engine/Maps/Entry")),true,
   FString::Printf(TEXT("Course=%d"),G->Random.GetInitialSeed()));
}
void ADamHero::TogglePause(){
 if(!Mode(this)->End)UGameplayStatics::SetGamePaused(this,!UGameplayStatics::IsGamePaused(this));
}
void ADamHero::Tell(FString Text,FLinearColor Color){
 Message=Text;MessageColor=Color;MessageTime=1.6f;
}
bool ADamItem::HasLoot() const{
 auto* G=GetWorld()->GetAuthGameMode<ADamMode>();
 return G->Rewards.FRand()<G->Rules.LootChance;
}
void ADamItem::DropReward(){
 Mode(this)->Place(K::Mystery,Origin+FVector(0,0,5));
 Hero(this)->Tell(TEXT("Находка в ящике"),Gold);
}
void ADamItem::Deflect(){Hero(this)->Tell(TEXT("Сталь не пробить"),Snow);}
void ADamItem::ShowCrack(){
 SetActorScale3D(GetActorScale3D()*.84f);
 Hero(this)->Tell(FString::Printf(TEXT("Осталось ударов: %d"),Hits),Gold);
}
void ADamMode::SetLayout(int32 Pattern){Layout=Pattern;}
void ADamHero::Strike()
{
 auto* G=Mode(this);
 if(!G||G->End||Attack>0)return;
 Attack=G->Rules.Cooldown;
 Cue(this,TEXT("Strike"));
 for(ADamItem* I:G->Items){
  if(!IsValid(I)||(I->Kind!=K::Wood&&I->Kind!=K::Steel))continue;
  const FVector D=I->GetActorLocation()-GetActorLocation();
  if(D.Size()<=G->Rules.Reach&&FVector::DotProduct(D.GetSafeNormal2D(),GetActorForwardVector())>.42f){
   if(I->Hits==1){G->Broken++;Cue(this,TEXT("Crate"));Tell(TEXT("Ящик разбит"),Gold);}
   I->Struck();
   break;
  }
 }
}
void ADamHero::Tick(float Dt)
{
 Super::Tick(Dt);
 auto* G=Mode(this);
#if WITH_EDITOR
 // Optional movement test. Use the same movement component and proximity checks as a player.
 if(FParse::Param(FCommandLine::Get(),TEXT("DamRoute"))){
  if(G&&G->End){
   if(FParse::Param(FCommandLine::Get(),TEXT("DamGallery"))){
    if(Attack<=0){
     FScreenshotRequest::RequestScreenshot(false);
     Attack=1;
    }else Attack+=Dt;
    if(Attack<2)return;
   }
   UE_LOG(LogTemp,Display,TEXT("DAM_ROUTE %s"),G->Won?TEXT("PASS"):TEXT("FAIL"));
   FPlatformMisc::RequestExit(false);
   return;
  }
  if(G&&G->Room){
   if(GetWorld()->GetTimeSeconds()>150){
    UE_LOG(LogTemp,Error,TEXT("DAM_ROUTE timeout at %s"),*GetActorLocation().ToString());
    FPlatformMisc::RequestExit(false);
    return;
   }
   const FVector Pos=GetActorLocation();
   FVector Goal(G->Length-350,0,0);
   bool InHall=false;
   for(auto P:G->Checkpoints){
    if(Pos.X>P.X+110)continue;
    InHall=true;
    Goal=FVector(P.X+150,P.Y,0);
    if(Pos.X>P.X-245&&Pos.X<P.X-120&&CanJump())Jump();
    if(Pos.X>P.X)StopJumping();
    break;
   }
   if(!InHall){
    const K Target=G->IsFinal()?K::Stone:(G->Room%2?K::Risk:K::Normal);
    for(ADamItem* I:G->Items)if(IsValid(I)&&I->Kind==Target)Goal=I->GetActorLocation();
   }
   AddMovementInput((Goal-Pos).GetSafeNormal2D());
  }
 }
#endif

 if(!G||G->End||!G->Room)return;
 G->RunTime+=Dt;
 for(float* T:{&MessageTime,&Slow,&Shield,&Mud,&Grace,&Attack}) *T=FMath::Max(0.f,*T-Dt);
 GetCharacterMovement()->MaxWalkSpeed=G->Rules.Walk*(Mud>0?G->Rules.MudFactor:1.f);
 Stride+=GetVelocity().Size2D()*Dt*.025f;
 if(Hammer)Hammer->SetRelativeRotation(FRotator(Attack>0?-116*FMath::Sin(PI*Attack/G->Rules.Cooldown):0,0,0));
 for(int i=0;i<Feet.Num();++i)Feet[i]->SetRelativeLocation(FVector((i?1:-1)*15*FMath::Sin(Stride),i?16:-16,-63));
 // A door can replace the whole room, so stop iterating immediately after contact.
 for(int i=0;i<G->Items.Num();++i){
  ADamItem* I=G->Items[i];
  if(!IsValid(I))continue;
  const FVector D=GetActorLocation()-I->GetActorLocation();
  bool Door=I->Kind==K::Risk||I->Kind==K::Normal;
  if(I->Kind==K::Wood||I->Kind==K::Steel)continue;
  if(D.Size2D()>(Door?155:I->Kind==K::Spike?111:94)||D.Z>(Door?500:100))continue;
  if((I->Kind==K::Spike||I->Kind==K::Blade)&&Grace>0)continue;
  if(I->Kind==K::Spike&&Shield>0)continue;
  Touch(I);
  break;
 }
}

void ADamHero::Touch(ADamItem* I)
{
 K Type=I->Kind;
 if(Type>=K::Clock&&Type<=K::Heart)I->Destroy();
 Contact(Type);
}
void ADamHero::Hurt(bool Moving)
{
 auto* G=Mode(this);
 Tell(FString::Printf(TEXT("Урон  −%.0f"),Moving?G->Rules.BladeDamage:G->Rules.SpikeDamage),Coral);
 G->HitInRoom=true;
 Grace=G->Rules.Grace;
 Life=FMath::Max(0.f,Life-(Moving?G->Rules.BladeDamage:G->Rules.SpikeDamage));
 if(Life<=0)G->End=true;
 Cue(this,Life>0?TEXT("Hurt"):TEXT("Loss"));
}
void ADamHero::ApplyClock(){Cue(this,TEXT("Pick"));Tell(TEXT("Пилы замедлены"),Cyan);Slow=Mode(this)->Rules.SlowTime;}
void ADamHero::ApplyShield(){Cue(this,TEXT("Pick"));Tell(TEXT("Защита от шипов"),Gold);Shield=Mode(this)->Rules.PhaseTime;}
void ADamHero::ApplyMud(){Cue(this,TEXT("Mud"));Tell(TEXT("Движение замедлено"),Coral);Mud=Mode(this)->Rules.MudTime;}
void ADamHero::Restore(){Cue(this,TEXT("Pick"));Tell(TEXT("Аптечка"),Lime);auto& R=Mode(this)->Rules; Life=FMath::Min(R.Life,Life+R.Heal);}
void ADamHero::FinishRun(){Cue(this,TEXT("Victory"));auto* G=Mode(this);
 G->Won=G->End=true;
 G->CompleteRoom();
 if(G->Score()>G->Best){
  G->Record=true;
  G->Best=G->Score();
  // Automated runs must never replace a player's personal best.
  if(!FParse::Param(FCommandLine::Get(),TEXT("DamRoute"))&&!FParse::Param(FCommandLine::Get(),TEXT("DamCheck"))){
   GConfig->SetInt(TEXT("Dam.Records"),TEXT("Best"),G->Best,GGameUserSettingsIni);
   GConfig->Flush(false,GGameUserSettingsIni);
  }
 }
}
void ADamHero::EnterRoom(bool Harder){Cue(this,TEXT("Door"));Mode(this)->CompleteRoom();Mode(this)->Generate(Harder);}
K ADamHero::RollPrize(){auto* G=Mode(this);return G->Rewards.FRand()<G->Rules.MysteryGoodChance?(G->Rewards.RandRange(0,1)?K::Clock:K::Shield):K::Mud;}

ADamItem::ADamItem()
{
 RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Pivot"));
 PrimaryActorTick.bCanEverTick=true;
}
void ADamItem::Init(K T,float Speed)
{
 Kind=T; Origin=GetActorLocation(); Rate=Speed;
 Phase=Mode(this)->Random.FRand()*2*PI;
 if(T==K::Spike){
  Part(this,{0,0,-38},{185,174,7},Ink);
  Part(this,{0,0,-34},{166,156,10},Coral);
  for(int x=-1;x<=1;x++)for(int y=-1;y<=1;y++)Part(this,{x*50.,y*48.,-4},{44,44,74},Coral,TEXT("Cone"));
 }else if(T==K::Blade){
  Part(this,{0,0,-55},{134,134,5},Ink,TEXT("Cylinder"));
  Part(this,{0,0,0},{120,120,24},Ink,TEXT("Cylinder"));
  for(int j=0;j<4;j++)Part(this,{0,0,0},{140,31,20},Coral)->SetRelativeRotation({0,j*45.,0});
  Part(this,{0,0,15},{44,44,14},Gold,TEXT("Cylinder"));
 }else if(T==K::Wood||T==K::Steel){
  Hits=T==K::Wood?Mode(this)->Rules.WoodHits:0;
  Part(this,{0,0,0},{118,118,118},Hits?FLinearColor(.57f,.24f,.055f):Slate,TEXT("Cube"),true);
  for(int j:{-1,1})Part(this,{60.*j,0,0},{5,128,12},Hits?Gold:Ink)->SetRelativeRotation({0,0,37});
  for(int j:{-1,1})Part(this,{0,0,j*40.},{122,122,10},Hits?Gold:Ink);
 }else if(T==K::Normal||T==K::Risk){
  auto C=T==K::Risk?Gold:Cyan;
  for(int j:{-1,1})Part(this,{0,j*140.,155},{46,22,310},C);
  Part(this,{32,0,151},{12,258,300},Ink);
  for(int j=0;j<3;j++)Part(this,{-130.-j*55,0,3},{23,185.-j*32,3},C);
  Part(this,{0,0,310},{46,302,24},C);
  Part(this,{0,0,2},{200,265,4},C);
  Part(this,{-12,0,205},{20,94,22},C);
  if(T==K::Risk)Part(this,{-12,0,205},{20,22,94},Lime);
 }else{
  auto C=T==K::Clock?Cyan:T==K::Shield?Gold:T==K::Mud?FLinearColor(.68f,.1f,1):T==K::Heart?Lime:T==K::Stone?Gold:Snow;
  Part(this,{0,0,-56},{90,90,9},C,TEXT("Cylinder"));
  if(T==K::Shield){
   for(int a:{-1,1})Part(this,{0,0,0},{9,59,59},Gold)->SetRelativeRotation({0,90.*(a+1)/2,45});
  }else if(T==K::Heart){
   Part(this,{0,0,0},{23,80,23},Lime);Part(this,{0,0,0},{23,23,80},Lime);
  }else if(T==K::Stone){
   for(int j:{-1,1})Part(this,{0,0,40+j*50.},{140,140,100},Gold,TEXT("Cone"))->SetRelativeRotation({j>0?0.:180.,0,0});
  }else{
   Part(this,{0,0,0},{53,53,53},C,T==K::Clock?TEXT("Sphere"):TEXT("Cube"))->SetRelativeRotation({0,0,45});
  }
 }
}
void ADamItem::Tick(float Dt)
{
 Super::Tick(Dt);
 auto* H=Hero(this);
 if(!H||Mode(this)->End)return;
 if(Kind==K::Blade){
  Phase+=Rate*Dt*(H->Slow>0?Mode(this)->Rules.SlowFactor:1);
  SetActorLocation(Origin+FVector(0,(Mode(this)->Layout>=2?245.:325.)*FMath::Sin(Phase),0));
  SetActorRotation({0,Phase*180.,0});
  }else if(Kind>=K::Clock&&Kind<=K::Stone){
  AddActorLocalRotation(FRotator(0,65*Dt,0));
 }
}
ADamMode::ADamMode()
{
 DefaultPawnClass=ADamHero::StaticClass();
 HUDClass=ADamHUD::StaticClass();
 ItemClass=ADamItem::StaticClass();
 RoomClass=AActor::StaticClass();
}
void ADamMode::InitGame(const FString& Map,const FString& Options,FString& Error)
{
 Super::InitGame(Map,Options,Error);
 Random.GenerateNewSeed();
#if WITH_EDITOR
 int32 Seed;
 if(FParse::Value(FCommandLine::Get(),TEXT("DamSeed="),Seed))Random.Initialize(Seed);
#endif
 if(UGameplayStatics::HasOption(Options,TEXT("Course")))
  Random.Initialize(UGameplayStatics::GetIntOption(Options,TEXT("Course"),42));
 Rewards.Initialize(Random.GetInitialSeed()^0x52371);
 GConfig->GetInt(TEXT("Dam.Records"),TEXT("Best"),Best,GGameUserSettingsIni);
 if(Balance)if(auto* R=Balance->FindRow<FRunRules>("Run",TEXT("Run settings"))) Rules=*R;
 Rules.Life=FMath::Max(1.f,Rules.Life);
 Rules.Cooldown=FMath::Max(.05f,Rules.Cooldown);
 Rules.WoodHits=FMath::Max(1,Rules.WoodHits);
 Rules.Walk=FMath::Max(100.f,Rules.Walk);
 Total=Random.RandRange(FMath::Clamp(Rules.MinRooms,6,10),FMath::Clamp(Rules.MaxRooms,FMath::Clamp(Rules.MinRooms,6,10),10));
}
void ADamMode::BeginPlay()
{
 Super::BeginPlay();
 auto* Sun=GetWorld()->SpawnActor<ADirectionalLight>(FVector(0,0,1200),FRotator(-58,27,0));
 Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
 Sun->GetLightComponent()->SetIntensity(3);
 Sun->GetLightComponent()->SetCastShadows(false);
 auto* Fill=GetWorld()->SpawnActor<ADirectionalLight>(FVector(0,0,800),FRotator(-32,195,0));
 Fill->GetLightComponent()->SetMobility(EComponentMobility::Movable);
 Fill->GetLightComponent()->SetIntensity(2);
 Fill->GetLightComponent()->SetCastShadows(false);
 auto* H=Hero(this);
 if(!H){UE_LOG(LogTemp,Error,TEXT("Missing hero"));return;}
 H->Life=Rules.Life;
 H->GetCharacterMovement()->JumpZVelocity=Rules.Jump;
 Part(H,{0,0,0},{46,60,74},Gold);
 Part(H,{-22,0,6},{22,45,56},Ink);
 Part(H,{-35,0,12},{6,29,8},Cyan);
 Part(H,{0,0,33},{52,58,14},Ink,TEXT("Cylinder"));
 Part(H,{0,0,72},{71,71,10},Gold,TEXT("Cylinder"));
 Part(H,{-29,0,53},{14,25,11},Slate);
 Part(H,{0,0,58},{63,63,59},Snow,TEXT("Sphere"));
 Part(H,{17,0,57},{40,61,28},Ink,TEXT("Sphere"));
 for(int s:{-1,1}){
  H->Feet.Add(Part(H,{0,16.*s,-63},{29,24,52},Slate));
  Part(H,{0,38.*s,3},{23,19,62},Snow);
 }
 H->Hammer=Part(H,{30,53,4},{11,11,86},Ink,TEXT("Cylinder"));
 auto* Head=Part(H,{30,53,43},{53,25,26},Cyan);
 Head->AttachToComponent(H->Hammer,FAttachmentTransformRules::KeepWorldTransform);
 for(int j:{-1,1}){
  auto* Cap=Part(H,{30+j*26.,53,43},{8,29,30},Slate);
  Cap->AttachToComponent(H->Hammer,FAttachmentTransformRules::KeepWorldTransform);
 }
 Generate(false);
#if WITH_EDITOR
 if(FParse::Param(FCommandLine::Get(),TEXT("DamPreview"))){
  FTimerHandle Shot,Done;
  GetWorldTimerManager().SetTimer(Shot,[](){FScreenshotRequest::RequestScreenshot(false);},8.f,false);
  GetWorldTimerManager().SetTimer(Done,[](){FPlatformMisc::RequestExit(false);},12.f,false);
 }
 // Exercise the real Blueprint routes in an unattended game session.
 if(FParse::Param(FCommandLine::Get(),TEXT("DamCheck"))){
  auto Has=[&](K T){for(ADamItem* I:Items)if(IsValid(I)&&I->Kind==T)return true;return false;};
  bool Ok=Balance&&Room==1&&Total>=6&&Total<=10;
  for(int i=0;i<Items.Num();i++){
   ADamItem* I=Items[i];
   if(I->Kind==K::Wood){
    for(int j=0;j<Rules.WoodHits&&IsValid(I);j++)I->Struck();
    Ok&=!IsValid(I);
   }else if(I->Kind==K::Steel){I->Struck();Ok&=IsValid(I);}
  }
  H->Contact(K::Spike);Ok&=H->Life==Rules.Life-Rules.SpikeDamage;
  H->Contact(K::Heart);Ok&=H->Life==Rules.Life;
  H->Contact(K::Clock);H->Contact(K::Shield);H->Contact(K::Mud);
  Ok&=H->Slow>0&&H->Shield>0&&H->Mud>0;
  H->Slow=H->Shield=H->Mud=0;H->Contact(K::Mystery);
  Ok&=H->Slow+H->Shield+H->Mud>0;
  for(int n=1;n<=Total;n++){
   Ok&=(Layout>=2)==(n%2==0);
   Ok&=Room==n&&Has(K::Blade)&&Has(K::Spike)&&Has(K::Heart)==(n%2==0);
   Ok&=Has(K::Stone)==(n==Total)&&Has(K::Normal)==(n<Total)&&Has(K::Risk)==(n<Total);
   if(n<Total)H->Contact(n%2?K::Risk:K::Normal);
  }
  H->Contact(K::Stone);
  Ok&=Clean==Total-1&&Rank==Total/2&&Score()>0;
  bool Victory=Won&&End;
  Won=End=false;
  H->Life=1;H->Contact(K::Blade);
  Ok&=End&&!Won&&H->Life==0;

  UE_LOG(LogTemp,Display,TEXT("DAM_CHECK %s"),Ok&&Victory?TEXT("PASS"):TEXT("FAIL"));
  FPlatformMisc::RequestExit(false);
 }
#endif

}
void ADamMode::Place(K T,FVector P)
{
 auto* I=GetWorld()->SpawnActor<ADamItem>(ItemClass,P,FRotator::ZeroRotator);
 I->Init(T,Rules.BladeSpeed+Rank*Rules.SpeedStep);
 Items.Add(I);
}
void ADamMode::CompleteRoom()
{
 if(!HitInRoom)++Clean;
 HitInRoom=false;
}
int32 ADamMode::Score() const
{
 // Normalize for run length so a six-room run can compete with ten rooms.
 if(Total<=1)return 0;
 return (1000*Clean+50*Broken)/Total + 1500*Rank/(Total-1);
}
void ADamMode::PrepareRoom(bool Harder)
{
 for(ADamItem* I:Items)if(IsValid(I))I->Destroy();
 Items.Reset();
 if(Shell)Shell->Destroy();
 Shell=GetWorld()->SpawnActor<AActor>(RoomClass,FVector::ZeroVector,FRotator::ZeroRotator);
 if(!Shell->GetRootComponent()){
  auto* Root=NewObject<USceneComponent>(Shell);
  Shell->SetRootComponent(Root);Root->RegisterComponent();
 }
 Room++;
 if(Harder)Rank++;
 PlanHall(Harder,Random.RandRange(0,1)!=0);
 Length=1450+800*FMath::Clamp(Rules.Rows+(Harder?Rules.ExtraRows:0),2,8);
 auto* H=Hero(this);
 H->StopJumping();
 H->GetCharacterMovement()->StopMovementImmediately();
 H->SetActorLocationAndRotation(FVector(510,0,100),FRotator::ZeroRotator);
 H->GetController()->SetControlRotation({-19,0,0});
 UE_LOG(LogTemp,Display,TEXT("DAM ROOM %d/%d rank %d life %.0f"),Room,Total,Rank,H->Life);
}
void ADamMode::BuildHall()
{
 const double M=Length/2;
 Part(Shell,{M,0,850},{Length+300,2150,34},Ink);
 for(double x=200;x<Length;x+=500){
  Part(Shell,{x,0,801},{65,2010,75},Slate);
  Part(Shell,{x,0,758},{34,910,12},Snow);
 }
 Part(Shell,{M,0,-36},{Length,2000,72},FLinearColor(.052f,.10f,.145f),TEXT("Cube"),true);
 for(int y=-750;y<=750;y+=250)Part(Shell,{M,double(y),.5},{Length,3,1},Ink);
 for(double x=0;x<Length;x+=250)Part(Shell,{x,0,.4f},{4,2000,1},Ink);
 for(int j:{-1,1}){
  Part(Shell,{M,1000.*j,415},{Length,40,830},Ink,TEXT("Cube"),true);
  Part(Shell,{M,976.*j,120},{Length,10,14},Cyan);
  Part(Shell,{M,973.*j,610},{Length,26,34},Slate);
  Part(Shell,{M,973.*j,668},{Length,24,24},Gold);
  Part(Shell,{M,845.*j,1},{Length,9,2},Gold);
  for(double x=200;x<Length;x+=500){
   Part(Shell,{x,985.*j,405},{74,64,810},Slate);
   Part(Shell,{x,949.*j,490},{39,8,350},Cyan);
  }
 }
 Part(Shell,{0,0,88},{40,2000,180},Ink,TEXT("Cube"),true);
 for(int j=0;j<Total;j++){
  Part(Shell,{Length-31.,(j-(Total-1)*.5)*103.,420},{12,79,22},j<Room?Gold:Slate);
 }
 Part(Shell,{Length,0,415},{50,2000,830},Ink,TEXT("Cube"),true);
 for(int j:{-1,1})Part(Shell,{24,140.*j,87},{20,18,174},Coral);
}
void ADamMode::Scatter()
{
 // Gates always leave a corridor. Its centre alternates or follows a bend.
 Checkpoints.Reset();
 int N=FMath::RoundToInt((Length-1450)/800);
 int First=Random.RandRange(0,1), Side=Random.RandRange(0,1)?1:-1;
 for(int i=0;i<N;i++){
  const double X=1050+i*800+Random.RandRange(-32,32);
  int S=Side*(i%2?1:-1);
  double Y=(Layout%2?S:(i<N/2?Side:-Side))*(Layout>=2?245.:165.);
  double Gap=Layout>=2?335.:415.;
  Checkpoints.Add(FVector(X,Y,0));
  for(int J:{-1,1}){
   double Edge=Y+Gap*J,Width=975-FMath::Abs(Edge);
   double Mid=Edge+J*Width/2;
   Part(Shell,{X,Mid,3},{132,Width,5},Slate);
   Part(Shell,{X,Mid,119},{95,Width,238},Ink,TEXT("Cube"),true);
   Part(Shell,{X,Mid,238},{103,Width,9},Slate);
   Part(Shell,{X,Edge,120},{102,12,240},Layout>=2?Gold:Cyan);
   for(int A=-1;A<=1;A++)Part(Shell,{X-49,Mid+J*A*60,115},{6,20,91},Gold)->SetRelativeRotation({0,0,25.*J});
  }
  bool Blade=(i+First)%2!=0;
  Place(Blade?K::Blade:K::Spike,{X,Y,Blade?61.:42.});
  if(Blade)Part(Shell,{X,Y,2},{16,Gap*2,3},Coral);
  if(!Blade&&Rank>0&&Random.RandRange(0,8)<Rank)Place(K::Spike,{X,Y-S*198,42});
  Place(static_cast<K>(Random.RandRange((int)K::Clock,(int)K::Mystery)),{X+365,S*425.,65});
  Place(i%2?K::Steel:K::Wood,{X+400,-S*485.,60});
 }
}
void ADamMode::AddMedicine(){Place(K::Heart,{Length-650,0,65});}
void ADamMode::AddStone(){Place(K::Stone,{Length-240,0,65});}
void ADamMode::AddExits(){
 int S=Random.RandRange(0,1)?1:-1;
 Place(K::Normal,{Length-105,480.*S,0});
 Place(K::Risk,{Length-105,-480.*S,0});
}
