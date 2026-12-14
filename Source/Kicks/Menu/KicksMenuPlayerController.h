#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Core/KicksTypes.h"
#include "KicksMenuPlayerController.generated.h"

class ACameraActor;

/** Uma opção do menu principal. */
USTRUCT(BlueprintType)
struct FKicksMenuEntry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Kicks|Menu")
	FString Label;

	UPROPERTY(BlueprintReadOnly, Category = "Kicks|Menu")
	FString Description;
};

/**
 * Controller do menu principal offline (#16).
 * Navegação por teclado (W/S, setas, Enter/Espaço) ou controle (direcional/analógico, A),
 * lida por polling para não depender de assets de Enhanced Input.
 */
UCLASS()
class KICKS_API AKicksMenuPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AKicksMenuPlayerController();

	UFUNCTION(BlueprintPure, Category = "Kicks|Menu")
	const TArray<FKicksMenuEntry>& GetEntries() const { return Entries; }

	UFUNCTION(BlueprintPure, Category = "Kicks|Menu")
	int32 GetSelectedIndex() const { return SelectedIndex; }

	UFUNCTION(BlueprintCallable, Category = "Kicks|Menu")
	void MoveSelection(int32 Delta);

	UFUNCTION(BlueprintCallable, Category = "Kicks|Menu")
	void ConfirmSelection();

	/** Índice após mover Delta numa lista de Count itens, dando a volta nas pontas. Puro para teste. */
	static int32 WrapIndex(int32 Current, int32 Delta, int32 Count);

	/** Índices fixos das opções. */
	static constexpr int32 EntryTraining = 0;
	static constexpr int32 EntryVersusCPU = 1;
	static constexpr int32 EntryLocalTwoPlayers = 2;
	static constexpr int32 EntryQuit = 3;

protected:
	virtual void BeginPlay() override;
	virtual void PlayerTick(float DeltaTime) override;

	/** Tempo mínimo entre dois passos de navegação quando a tecla/analógico fica pressionado. */
	UPROPERTY(EditDefaultsOnly, Category = "Kicks|Menu")
	float RepeatDelaySec = 0.28f;

	/** Velocidade da órbita lenta da câmera sobre o campo (graus/s). */
	UPROPERTY(EditDefaultsOnly, Category = "Kicks|Menu")
	float CameraOrbitDegPerSec = 4.0f;

private:
	UPROPERTY(Transient)
	TArray<FKicksMenuEntry> Entries;

	UPROPERTY(Transient)
	TObjectPtr<ACameraActor> MenuCamera;

	int32 SelectedIndex = 0;
	float RepeatCooldown = 0.0f;
	float OrbitYawDeg = -35.0f;
	bool bConfirmed = false;

	bool AnyJustPressed(const TArray<FKey>& Keys) const;
	bool AnyDown(const TArray<FKey>& Keys) const;
	void UpdateCamera(float DeltaTime);
};
