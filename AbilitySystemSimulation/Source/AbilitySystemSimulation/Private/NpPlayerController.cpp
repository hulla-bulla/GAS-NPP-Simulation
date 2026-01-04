// Copyright Yohoho Productions / Sirkai

#include "NpPlayerController.h"

#include "NetworkPredictionPlayerControllerComponent.h"

ANpPlayerController::ANpPlayerController()
{
	RPCHandlerComponent = CreateDefaultSubobject<UNetworkPredictionPlayerControllerComponent>(TEXT("RPCHandlerComponent"));
	check(RPCHandlerComponent);
	RPCHandlerComponent->SetNetAddressable();
	RPCHandlerComponent->SetIsReplicated(true);
}

void ANpPlayerController::ReceivedPlayer()
{
	Super::ReceivedPlayer();
	
	if (RPCHandlerComponent && HasAuthority())
	{
		RPCHandlerComponent->Activate(true);
	}
}
