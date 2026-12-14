#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Core/KicksGameInstance.h"
#include "Menu/KicksMenuPlayerController.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FKicksOfflineFlowTest, "Kicks.Offline.MenuAndLocalPlayers",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FKicksOfflineFlowTest::RunTest(const FString& Parameters)
{
	// Navegação do menu dá a volta nas pontas.
	TestEqual(TEXT("Desce"), AKicksMenuPlayerController::WrapIndex(0, 1, 4), 1);
	TestEqual(TEXT("Sobe do topo vai para o fim"), AKicksMenuPlayerController::WrapIndex(0, -1, 4), 3);
	TestEqual(TEXT("Desce do fim volta ao topo"), AKicksMenuPlayerController::WrapIndex(3, 1, 4), 0);
	TestEqual(TEXT("Lista vazia"), AKicksMenuPlayerController::WrapIndex(2, 1, 0), 0);

	// 1 jogador: todos os dispositivos ficam com o jogador 0 (correção do Xbox como Gamepad 1).
	{
		const TArray<int32> A = UKicksGameInstance::ComputeDevicePlayerAssignment({ 0, 1, 2 }, 0, 1);
		TestEqual(TEXT("1P: três dispositivos"), A.Num(), 3);
		TestTrue(TEXT("1P: todos no jogador 0"), A[0] == 0 && A[1] == 0 && A[2] == 0);
	}

	// 2 jogadores: padrão (teclado + 1º controle) no jogador 0, próximo controle no jogador 1.
	{
		const TArray<int32> A = UKicksGameInstance::ComputeDevicePlayerAssignment({ 0, 1 }, 0, 2);
		TestTrue(TEXT("2P: padrão no jogador 0"), A[0] == 0);
		TestTrue(TEXT("2P: segundo controle no jogador 1"), A[1] == 1);
	}

	// Ordem dos ids não importa e controles extras voltam para o jogador 0.
	{
		const TArray<int32> A = UKicksGameInstance::ComputeDevicePlayerAssignment({ 5, 0, 3 }, 0, 2);
		TestTrue(TEXT("2P: id 3 é o próximo controle"), A[2] == 1);
		TestTrue(TEXT("2P: id 5 sobra e fica no jogador 0"), A[0] == 0);
		TestTrue(TEXT("2P: padrão no jogador 0"), A[1] == 0);
	}

	return true;
}
#endif
