# GAS-NPP-Simulation (AbilitySystemSimulation)

A plugin that integrates Epic's Gameplay Ability System (GAS) with the Network Prediction Plugin (NPP) to provide client-side ability prediction and server reconciliation. Designed to work seamlessly with the Mover plugin for predicted character movement.

## Requirements

**CRITICAL:** This plugin requires a forked engine with modified plugins from:
https://github.com/Sabri-Kai/UnrealEngineNPP/tree/GAS-NPP-5.5

**Required Engine Plugins:**
- GameplayAbilities (forked version)
- NetworkPrediction
- NetworkPredictionExtras
- Mover
- EnhancedInput
- MotionWarping (optional)

**Discord Support:** https://discord.gg/C4nvcG4bbG

---

## Quick Start

### 1. Setup Character

```cpp
#include "Abilities/NpAbilitySystemComponent.h"

class AMyCharacter : public ACharacter
{
    UPROPERTY(VisibleAnywhere)
    UNpAbilitySystemComponent* AbilitySystemComp;

    // Optional: Mover for predicted movement
    UPROPERTY(VisibleAnywhere)
    UMoverComponent* MoverComp;

public:
    AMyCharacter()
    {
        AbilitySystemComp = CreateDefaultSubobject<UNpAbilitySystemComponent>(TEXT("ASC"));
    }

    virtual void BeginPlay() override
    {
        Super::BeginPlay();
        AbilitySystemComp->InitAbilityActorInfo(this, this);
    }
};
```

### 2. Create Ability (Blueprint)

1. Create Blueprint based on `NpGameplayAbility`
2. In Details panel, add to **Activation Inputs**:
   - Input Action: Your `IA_Attack` or similar
   - Trigger Event: `Triggered` / `Started` / etc.
3. Override `OnSimulationTick` for per-frame logic
4. Use Prediction Task nodes for async operations

### 3. Create Ability (C++)

```cpp
#include "Abilities/NpGameplayAbility.h"
#include "Tasks/PlayMontageAndWaitPredictionTask.h"

UCLASS()
class UMyAttackAbility : public UNpGameplayAbility
{
    GENERATED_BODY()

    // Synced variable - identical on client/server
    USTRUCT()
    struct FAttackSyncData : public FBaseSyncVar
    {
        GENERATED_BODY()
        FVector TargetLocation;
    };

    UPROPERTY()
    FAttackSyncData SyncedAttack;

    UPROPERTY(Instanced)
    UPlayMontageAndWaitPredictionTask* MontageTask;

public:
    UMyAttackAbility(const FObjectInitializer& Initializer);

    virtual void ActivateAbility(...) override
    {
        Super::ActivateAbility(...);
        MontageTask->ExecuteTask(AttackMontage, 0.f, 1.0f);
    }

    virtual void OnSimulationTick(const FAbilitySystemTimeStep& TimeStep) override
    {
        // Per-frame logic during ability
    }
};
```

### 4. Configure Input

In **Project Settings > Ability Simulation Settings**:
- Add your Input Mapping Contexts to "Ability System Mapping Contexts"

```cpp
// At runtime, add context to ASC
AbilitySystemComp->AddMappingContext(MyMappingContext);
```

---

## Core Concepts

### Network Prediction Flow

```
Frame N:
  Client: ProduceInput() → captures Enhanced Input
  Client: SimulationTick() → executes abilities locally
  Server: Receives input, validates, produces authoritative state

Frame N+RTT:
  Client: Receives server state
  Client: RestoreFrame() → rolls back if different
  Client: Re-simulates frames N to current
```

### Synced Variables

Variables that must match between client/server:

```cpp
USTRUCT()
struct FMySyncVar : public FBaseSyncVar
{
    GENERATED_BODY()

    UPROPERTY()
    float ChargeAmount;
};

// In ability
UPROPERTY()
FMySyncVar Synced;

// Pre-rollback callback (optional)
UFUNCTION()
void PreRollbackSynced(const FMySyncVar& NewValue)
{
    // React before rollback
}
```

### Prediction Tasks

Async operations during ability execution:

| Task | Usage |
|------|-------|
| `UPlayMontageAndWaitPredictionTask` | Synchronized animation |
| `UWaitInputEventPredictionTask` | Wait for input |
| `USpawnProjectileAndWaitPredictionTask` | Spawn predicted projectile |
| `UWaitAttributeChangePredictionTask` | React to attribute changes |
| `UWaitGameplayEventPredictionTask` | Wait for events |
| `UTargetingPredictionTask` | Targeting with synced data |
| `UTickForDurationPredictionTask` | Time-based wait |

---

## Mover Integration

### Option 1: Via Gameplay Effect

```cpp
// Add UApplyMoveGameplayEffectComponent to GE
// Set MoveProcessor (e.g., UMoveToLayeredMoveCreator)
// Effect context origin = destination
```

### Option 2: Direct Access

```cpp
void UMyAbility::OnSimulationTick(const FAbilitySystemTimeStep& TimeStep)
{
    if (auto* Mover = GetAvatarActor()->FindComponentByClass<UMoverComponent>())
    {
        Mover->SetInputVelocity(GetSyncedControlRotation().Vector() * Speed);
    }
}
```

### Option 3: Root Motion

```cpp
// UNetMontageSimulator extracts root motion to Mover automatically
MontageTask->ExecuteTask(RootMotionMontage, 0.f, 1.0f);
```

---

## Key Classes Reference

### UNpAbilitySystemComponent

Central component replacing standard ASC:

```cpp
// Input management
void AddMappingContext(const UInputMappingContext* Context);
void RemoveMappingContext(const UInputMappingContext* Context);
FAbilityInputActionState GetSyncedInputActionState(const UInputAction* Action) const;

// Synced data
FRotator GetSyncedControlRotation() const;
FInstancedStruct GetSyncedCustomInput() const;

// Montage (use instead of standard ASC methods)
void PlaySyncedMontage(UAnimMontage* Montage, float Rate = 1.0f);
void StopSyncedMontage(UAnimMontage* Montage);

// Projectiles
UProjectilesSimulator* GetProjectilesSimulator();
```

### UNpGameplayAbility

Base ability class:

```cpp
// Override for per-frame logic
virtual void OnSimulationTick(const FAbilitySystemTimeStep& TimeStep);

// Called on rollback
virtual void OnAbilityRestored();

// Activation configuration
UPROPERTY(EditDefaultsOnly)
TArray<FAbilityActivationTrigger> ActivationInputs;

// Task instances (add via AddNativePredictionTask in constructor)
UPROPERTY(Instanced)
TArray<TObjectPtr<UBasePredictionTask>> PredictionTasksInstances;
```

### UBasePredictionTask

Foundation for async ability tasks:

```cpp
// Override for task logic
virtual void OnSimulationTick(const FAbilitySystemTimeStep& TimeStep);
virtual void StartTaskRollback();
virtual void OnOwningAbilityEnded(bool bWasCancelled);

// Synced data support
virtual void WriteToSyncedData(FAbilityTaskDataBase& OutData);
virtual void ReadFromSyncedData(const FAbilityTaskDataBase& InData);
```

---

## Differences from Standard GAS

| Feature | Standard GAS | GAS-NPP |
|---------|--------------|---------|
| Prediction | Prediction keys | NPP frame-based |
| Effects | RPC replication | Sync state |
| Montages | Standard playback | UNetMontageSimulator |
| Projectiles | Server-spawned | UProjectilesSimulator |
| Targeting | WaitTargetData | UTargetingPredictionTask |
| Cues | Multicast RPC | Sync state |
| Input | Direct queries | Synced input commands |

---

## Configuration

### AbilitySimulationSettings (Developer Settings)

```cpp
// Project Settings > Ability Simulation Settings
UPROPERTY(Config, EditAnywhere)
TArray<TSoftObjectPtr<const UInputMappingContext>> AbilitySystemMappingContexts;
```

### Component Defaults

```cpp
UPROPERTY(EditDefaultsOnly)
TArray<TSubclassOf<UAttributeSet>> DefaultAttributes;

UPROPERTY(EditDefaultsOnly)
TArray<TSubclassOf<UNpGameplayAbility>> DefaultAbilities;

UPROPERTY(EditDefaultsOnly)
TArray<TSubclassOf<UGameplayEffect>> DefaultEffects;
```

---

## File Structure

```
AbilitySystemSimulation/
├── Public/
│   ├── Abilities/
│   │   ├── NpAbilitySystemComponent.h    # Main component
│   │   └── NpGameplayAbility.h           # Base ability
│   ├── Tasks/
│   │   ├── BasePredictionTask.h          # Task base class
│   │   ├── PlayMontageAndWaitPredictionTask.h
│   │   ├── WaitInputEventPredictionTask.h
│   │   ├── SpawnProjectileAndWaitPredictionTask.h
│   │   └── ...
│   ├── DataTypes/
│   │   ├── AbilitySimInputCmd.h          # Input state
│   │   ├── AbilitySimSyncState.h         # Sync state
│   │   └── BaseSyncedVariableData.h      # Synced vars
│   ├── MontageSimulator/
│   │   └── NetMontageSimulator.h         # Montage sync
│   ├── ProjectilesSimulator/
│   │   └── ProjectilesSimulator.h        # Projectile sync
│   ├── Targeting/
│   │   └── TargetingProcessor.h          # Target selection
│   └── EffectsComponents/
│       └── ApplyMoveGameplayEffectComponent.h  # Mover integration
└── Private/
    └── [implementations]
```

---

## Troubleshooting

### Abilities not activating
- Check input mapping context is added to project settings
- Verify ActivationInputs array is configured
- Ensure input action is in a registered mapping context

### Rollback/desync issues
- Use synced variables for state that affects ability logic
- Don't use non-deterministic operations (random without synced seed)
- Check network conditions (high latency can cause frequent corrections)

### Montages not syncing
- Use `PlaySyncedMontage()` not standard ASC methods
- Ensure montage is same asset on client/server
- Check UNetMontageSimulator is properly initialized

### Projectiles not predicted
- Use `USpawnProjectileAndWaitPredictionTask` for spawning
- Projectile class must inherit from `ASyncedProjectileBase`
- Verify projectile movement is deterministic

---

*Plugin by Sabri-Kai | Discord: https://discord.gg/C4nvcG4bbG*
