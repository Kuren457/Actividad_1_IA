// Somnigraph - Actividad 1 (Steering Behaviors)

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SomniHUDWidget.generated.h"

class UTextBlock;
class UPanelWidget;

/**
 * HUD sencillo (UMG): Escapes, Absorciones, Capturas del Cazador, tiempo de ronda y estado del Núcleo.
 *
 * El árbol de widgets se construye en C++. Si en el futuro se crea un Widget Blueprint hijo con su
 * propio diseño, basta con llamar a sus TextBlocks igual que estas variables (BindWidgetOptional).
 */
UCLASS()
class ACTIVIDAD_1_VERA_XIMENEZ_MIGUEL_ANGEL_IA_API USomniHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly, Category="Somni|HUD", meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> ScoreText;

	UPROPERTY(BlueprintReadOnly, Category="Somni|HUD", meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> TimeText;

	UPROPERTY(BlueprintReadOnly, Category="Somni|HUD", meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> ScenarioText;

	UPROPERTY(BlueprintReadOnly, Category="Somni|HUD", meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> StateText;

	UPROPERTY(BlueprintReadOnly, Category="Somni|HUD", meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> StatusText;

	UPROPERTY(BlueprintReadOnly, Category="Somni|HUD", meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> MessageText;

	UPROPERTY(BlueprintReadOnly, Category="Somni|HUD", meta=(BindWidgetOptional))
	TObjectPtr<UTextBlock> HelpText;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	void BuildDefaultLayout();
	UTextBlock* MakeText(UPanelWidget* Parent, const FName Name, int32 FontSize, const FLinearColor& Color);
};
