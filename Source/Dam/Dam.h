#pragma once
#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "Dam.generated.h"

USTRUCT(BlueprintType)
struct FRunRules : public FTableRowBase
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 MinRooms=6;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 MaxRooms=10;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 Rows=3;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 ExtraRows=1;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) float Life=100;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) float Heal=35;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) float SpikeDamage=14;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) float BladeDamage=18;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) float Grace=1;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) float BladeSpeed=1.3f;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) float SpeedStep=.18f;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) float Walk=600;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) float Jump=560;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) float SlowTime=6;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) float PhaseTime=5;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) float MudTime=3;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) float SlowFactor=.25f;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) float MudFactor=.55f;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) float Reach=300;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) float Cooldown=.36f;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) int32 WoodHits=2;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) float MysteryGoodChance=.65f;
 UPROPERTY(EditAnywhere,BlueprintReadWrite) float LootChance=.45f;
};

UENUM(BlueprintType)
enum class ERelic : uint8 {Spike,Blade,Clock,Shield,Mud,Mystery,Heart,Stone,Wood,Steel,Normal,Risk};

UCLASS()
class DAM_API ADamItem : public AActor
{
 GENERATED_BODY()
public:
 ADamItem();
 UPROPERTY(BlueprintReadOnly) ERelic Kind=ERelic::Spike;
 UPROPERTY(BlueprintReadOnly) int32 Hits=0;
 FVector Origin;
 float Phase=0, Rate=0;
 UFUNCTION(BlueprintImplementableEvent) void Struck();
 UFUNCTION(BlueprintPure) bool IsBreakable() const {return Hits>0;}
 UFUNCTION(BlueprintCallable) void RemoveHit(){--Hits;}
 UFUNCTION(BlueprintPure) bool HasLoot() const;
 UFUNCTION(BlueprintCallable) void DropReward();
 UFUNCTION(BlueprintCallable) void ShowCrack();
 UFUNCTION(BlueprintCallable) void Deflect();
 void Init(ERelic K,float Speed);
 virtual void Tick(float Dt) override;
};

UCLASS()
class DAM_API ADamHero : public ACharacter
{
 GENERATED_BODY()
public:
 ADamHero();
 virtual void Tick(float Dt) override;
 virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
 UPROPERTY(BlueprintReadOnly) float Life=0;
 float Slow=0,Shield=0,Mud=0,Grace=0,Attack=0,Stride=0;
 UPROPERTY() TObjectPtr<class USpringArmComponent> Arm;
 UPROPERTY() TObjectPtr<UStaticMeshComponent> Hammer;
 UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Feet;
 float MessageTime=0;
 FString Message;
 FLinearColor MessageColor;
 void Tell(FString Text,FLinearColor Color);
 void TogglePause();
 void Strike();
 void RestartRun();
 void ReplayRun();
 void Forward(float V);
 void Side(float V);
 void Turn(float V);
 void Look(float V);
 UFUNCTION(BlueprintImplementableEvent,BlueprintCallable) void Contact(ERelic Type);
 UFUNCTION(BlueprintCallable) void Hurt(bool Moving);
 UFUNCTION(BlueprintCallable) void ApplyClock();
 UFUNCTION(BlueprintCallable) void ApplyShield();
 UFUNCTION(BlueprintCallable) void ApplyMud();
 UFUNCTION(BlueprintCallable) void Restore();
 UFUNCTION(BlueprintCallable) void FinishRun();
 UFUNCTION(BlueprintCallable) void EnterRoom(bool Harder);
 UFUNCTION(BlueprintPure) ERelic RollPrize();
 void Touch(ADamItem* It);
};

UCLASS()
class DAM_API ADamMode : public AGameModeBase
{
 GENERATED_BODY()
public:
 ADamMode();
 virtual void InitGame(const FString& Map,const FString& Options,FString& Error) override;
 virtual void BeginPlay() override;
 UPROPERTY(EditDefaultsOnly,BlueprintReadOnly) TObjectPtr<UDataTable> Balance;
 UPROPERTY(EditDefaultsOnly) TSubclassOf<ADamItem> ItemClass;
 UPROPERTY(EditDefaultsOnly) TSubclassOf<AActor> RoomClass;
 UPROPERTY(BlueprintReadOnly) FRunRules Rules;
 UPROPERTY(BlueprintReadOnly) int32 Room=0,Total=0,Rank=0;
 UPROPERTY(BlueprintReadOnly) bool End=false,Won=false;
 UPROPERTY() TArray<TObjectPtr<ADamItem>> Items;
 UPROPERTY() TObjectPtr<AActor> Shell;
 FRandomStream Random,Rewards;
 int32 Clean=0,Best=0;
 bool HitInRoom=false,Record=false;
 void CompleteRoom();
 int32 Score() const;
 float RunTime=0;

 UFUNCTION(BlueprintImplementableEvent) void PlanHall(bool Hard, bool Alternate);
 UFUNCTION(BlueprintCallable) void SetLayout(int32 Pattern);
 int32 Layout=0, Broken=0;
 float Length=0;
 TArray<FVector> Checkpoints;
 UFUNCTION(BlueprintImplementableEvent) void Generate(bool Risk);
 UFUNCTION(BlueprintCallable) void PrepareRoom(bool Harder);
 UFUNCTION(BlueprintCallable) void BuildHall();
 UFUNCTION(BlueprintCallable) void Scatter();
 UFUNCTION(BlueprintCallable) void AddMedicine();
 UFUNCTION(BlueprintCallable) void AddExits();
 UFUNCTION(BlueprintCallable) void AddStone();
 UFUNCTION(BlueprintPure) bool IsFinal() const {return Room==Total;}
 void Place(ERelic K,FVector P);
};

UCLASS()
class DAM_API ADamHUD : public AHUD
{
 GENERATED_BODY()
public:
 virtual void DrawHUD() override;
};
