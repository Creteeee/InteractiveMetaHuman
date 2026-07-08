// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Common/UdpSocketReceiver.h"
#include "UDPReceiverComponent.generated.h"

class FSocket;
class FUdpSocketReceiver;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnUDPMessageReceived, const FString&, Message);

/**
 * 蓝图可用的 UDP 字符串接收组件。
 * 默认监听 0.0.0.0:5005，接收 UTF-8 手势名（如 Wave / Idle / ThumbUp / Clap），
 * 并在游戏线程广播 OnMessageReceived。
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent, DisplayName = "UDP Receiver"))
class INTERACTIVEMETAHUMAN_API UUDPReceiverComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UUDPReceiverComponent();

	/** 收到 UTF-8 字符串后广播，参数为解码后的 Message */
	UPROPERTY(BlueprintAssignable, Category = "UDP")
	FOnUDPMessageReceived OnMessageReceived;

	/** BeginPlay 时是否自动开始监听 DefaultPort */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UDP")
	bool bAutoStart = true;

	/** 自动监听端口；也可在 StartListening 里传入其他端口 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UDP", meta = (ClampMin = "1", ClampMax = "65535"))
	int32 DefaultPort = 5005;

	/**
	 * 绑定地址，默认 0.0.0.0 表示本机 127.0.0.1 与局域网均可发送。
	 * 若只允许本机程序发送，可改为 127.0.0.1
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UDP")
	FString ListenAddress = TEXT("0.0.0.0");

	/** 开始监听指定端口；已在监听时会先 Stop 再重启 */
	UFUNCTION(BlueprintCallable, Category = "UDP")
	bool StartListening(int32 InPort);

	/** 停止监听并释放 Socket / 接收线程 */
	UFUNCTION(BlueprintCallable, Category = "UDP")
	void StopListening();

	/** 当前是否正在监听 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "UDP")
	bool IsListening() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void HandleDataReceived(const FArrayReaderPtr& Data, const FIPv4Endpoint& Sender);

	FSocket* ListenSocket = nullptr;
	FUdpSocketReceiver* SocketReceiver = nullptr;

	bool bIsListening = false;
};
