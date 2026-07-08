// Fill out your copyright notice in the Description page of Project Settings.

#include "UDPReceiverComponent.h"

#include "Async/Async.h"
#include "Common/UdpSocketBuilder.h"
#include "Common/UdpSocketReceiver.h"
#include "IPAddress.h"
#include "Sockets.h"
#include "SocketSubsystem.h"

UUDPReceiverComponent::UUDPReceiverComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UUDPReceiverComponent::BeginPlay()
{
	Super::BeginPlay();

	if (bAutoStart)
	{
		StartListening(DefaultPort);
	}
}

void UUDPReceiverComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopListening();
	Super::EndPlay(EndPlayReason);
}

bool UUDPReceiverComponent::StartListening(int32 InPort)
{
	if (InPort <= 0 || InPort > 65535)
	{
		UE_LOG(LogTemp, Warning, TEXT("UDPReceiver: Invalid port %d"), InPort);
		return false;
	}

	StopListening();

	FIPv4Address BindAddress = FIPv4Address::Any;
	if (!ListenAddress.IsEmpty() && ListenAddress != TEXT("0.0.0.0"))
	{
		if (!FIPv4Address::Parse(ListenAddress, BindAddress))
		{
			UE_LOG(LogTemp, Warning, TEXT("UDPReceiver: Invalid ListenAddress '%s', fallback to 0.0.0.0"), *ListenAddress);
			BindAddress = FIPv4Address::Any;
		}
	}

	const FIPv4Endpoint Endpoint(BindAddress, InPort);

	ListenSocket = FUdpSocketBuilder(TEXT("InteractiveMetaHumanUDPListenSocket"))
		.AsNonBlocking()
		.AsReusable()
		.BoundToEndpoint(Endpoint)
		.WithReceiveBufferSize(2 * 1024 * 1024)
		.Build();

	if (!ListenSocket)
	{
		UE_LOG(LogTemp, Error, TEXT("UDPReceiver: Failed to bind %s:%d"), *BindAddress.ToString(), InPort);
		return false;
	}

	SocketReceiver = new FUdpSocketReceiver(ListenSocket, FTimespan::FromMilliseconds(100), TEXT("InteractiveMetaHumanUDPReceiver"));
	SocketReceiver->OnDataReceived().BindUObject(this, &UUDPReceiverComponent::HandleDataReceived);
	SocketReceiver->Start();

	bIsListening = true;
	UE_LOG(LogTemp, Log, TEXT("UDPReceiver: Listening on %s:%d"), *BindAddress.ToString(), InPort);
	return true;
}

void UUDPReceiverComponent::StopListening()
{
	if (SocketReceiver)
	{
		SocketReceiver->Stop();
		delete SocketReceiver;
		SocketReceiver = nullptr;
	}

	if (ListenSocket)
	{
		ListenSocket->Close();
		ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->DestroySocket(ListenSocket);
		ListenSocket = nullptr;
	}

	if (bIsListening)
	{
		UE_LOG(LogTemp, Log, TEXT("UDPReceiver: Stopped"));
	}

	bIsListening = false;
}

bool UUDPReceiverComponent::IsListening() const
{
	return bIsListening;
}

void UUDPReceiverComponent::HandleDataReceived(const FArrayReaderPtr& Data, const FIPv4Endpoint& Sender)
{
	if (!Data.IsValid() || Data->Num() <= 0)
	{
		return;
	}

	const ANSICHAR* Utf8Data = reinterpret_cast<const ANSICHAR*>(Data->GetData());
	const int32 DataLength = Data->Num();

	FUTF8ToTCHAR Converter(Utf8Data, DataLength);
	FString Message(Converter.Length(), Converter.Get());
	Message.TrimStartAndEndInline();

	if (Message.IsEmpty())
	{
		return;
	}

	UE_LOG(LogTemp, Verbose, TEXT("UDPReceiver: Received '%s' from %s"), *Message, *Sender.ToString());

	TWeakObjectPtr<UUDPReceiverComponent> WeakThis(this);
	AsyncTask(ENamedThreads::GameThread, [WeakThis, Message]()
	{
		if (UUDPReceiverComponent* Component = WeakThis.Get())
		{
			Component->OnMessageReceived.Broadcast(Message);
		}
	});
}
