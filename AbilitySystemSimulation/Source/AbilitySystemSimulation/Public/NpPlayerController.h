// Copyright Yohoho Productions / Sirkai

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "NpPlayerController.generated.h"

class UNetworkPredictionPlayerControllerComponent;

UCLASS()
class ABILITYSYSTEMSIMULATION_API ANpPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ANpPlayerController();

	virtual void ReceivedPlayer() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Network Prediction")
	TObjectPtr<UNetworkPredictionPlayerControllerComponent> RPCHandlerComponent;
};
