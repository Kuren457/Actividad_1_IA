// Somnigraph - Actividad 1 (Steering Behaviors)

#include "UI/SomniHUDWidget.h"

#include "Agentes/SomniCoreNPC.h"
#include "Gameplay/SomniGameMode.h"
#include "Agentes/SomniHunterAI.h"
#include "Jugador/SomniPlayerController.h"
#include "SomniTypes.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Kismet/GameplayStatics.h"

TSharedRef<SWidget> USomniHUDWidget::RebuildWidget()
{
	// Sin diseño de Widget Blueprint: se construye el layout por defecto en C++.
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildDefaultLayout();
	}
	return Super::RebuildWidget();
}

void USomniHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::HitTestInvisible); // nunca captura el ratón
}

UTextBlock* USomniHUDWidget::MakeText(UPanelWidget* Parent, const FName Name, int32 FontSize, const FLinearColor& Color)
{
	UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);

	FSlateFontInfo Font = Text->GetFont();
	Font.Size = FontSize;
	Font.OutlineSettings.OutlineSize = 1;
	Font.OutlineSettings.OutlineColor = FLinearColor(0.f, 0.f, 0.f, 0.85f);
	Text->SetFont(Font);
	Text->SetColorAndOpacity(FSlateColor(Color));
	Text->SetShadowOffset(FVector2D(1.0, 1.0));
	Text->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.6f));

	if (UVerticalBox* VerticalBox = Cast<UVerticalBox>(Parent))
	{
		if (UVerticalBoxSlot* BoxSlot = VerticalBox->AddChildToVerticalBox(Text))
		{
			BoxSlot->SetPadding(FMargin(0.f, 2.f));
		}
	}
	return Text;
}

void USomniHUDWidget::BuildDefaultLayout()
{
	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = Root;

	// Panel superior izquierdo: marcador, tiempo y estado.
	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("ScorePanel"));
	Panel->SetBrushColor(FLinearColor(0.02f, 0.02f, 0.05f, 0.55f));
	Panel->SetPadding(FMargin(16.f, 12.f));
	if (UCanvasPanelSlot* PanelSlot = Root->AddChildToCanvas(Panel))
	{
		PanelSlot->SetAnchors(FAnchors(0.f, 0.f));
		PanelSlot->SetAlignment(FVector2D(0.0, 0.0));
		PanelSlot->SetPosition(FVector2D(24.0, 24.0));
		PanelSlot->SetAutoSize(true);
	}

	UVerticalBox* Lines = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("Lines"));
	Panel->SetContent(Lines);

	UTextBlock* Title = MakeText(Lines, TEXT("TitleText"), 20, FLinearColor(0.75f, 0.9f, 1.f));
	Title->SetText(FText::FromString(TEXT("SOMNIGRAPH  ·  Actividad 1")));
	ScoreText = MakeText(Lines, TEXT("ScoreText"), 16, FLinearColor::White);
	TimeText = MakeText(Lines, TEXT("TimeText"), 16, FLinearColor::White);
	ScenarioText = MakeText(Lines, TEXT("ScenarioText"), 16, FLinearColor(0.6f, 1.f, 0.85f));
	StateText = MakeText(Lines, TEXT("StateText"), 18, FLinearColor::White);
	StatusText = MakeText(Lines, TEXT("StatusText"), 12, FLinearColor(0.75f, 0.75f, 0.8f));

	// Mensajes de evento, arriba en el centro.
	MessageText = MakeText(nullptr, TEXT("MessageText"), 26, FLinearColor(1.f, 0.95f, 0.6f));
	MessageText->SetJustification(ETextJustify::Center);
	if (UCanvasPanelSlot* MessageSlot = Root->AddChildToCanvas(MessageText))
	{
		MessageSlot->SetAnchors(FAnchors(0.5f, 0.f));
		MessageSlot->SetAlignment(FVector2D(0.5, 0.0));
		MessageSlot->SetPosition(FVector2D(0.0, 40.0));
		MessageSlot->SetAutoSize(true);
	}

	// Ayuda de teclas, abajo a la izquierda.
	HelpText = MakeText(nullptr, TEXT("HelpText"), 13, FLinearColor(0.85f, 0.85f, 0.9f, 0.9f));
	HelpText->SetText(FText::FromString(TEXT("WASD mover  ·  F absorber  ·  P cazador  ·  G depuración  ·  C cámara  ·  R reiniciar (nuevo escenario)  ·  T cámara lenta")));
	if (UCanvasPanelSlot* HelpSlot = Root->AddChildToCanvas(HelpText))
	{
		HelpSlot->SetAnchors(FAnchors(0.f, 1.f));
		HelpSlot->SetAlignment(FVector2D(0.0, 1.0));
		HelpSlot->SetPosition(FVector2D(24.0, -20.0));
		HelpSlot->SetAutoSize(true);
	}
}

void USomniHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	const ASomniGameMode* GameMode = ASomniGameMode::Get(this);
	if (!GameMode)
	{
		return;
	}

	if (ScoreText)
	{
		ScoreText->SetText(FText::FromString(FString::Printf(
			TEXT("Escapes: %d\nAbsorciones: %d\nCapturas del Cazador: %d"),
			GameMode->Escapes, GameMode->Absorptions, GameMode->HunterCaptures)));
	}

	if (TimeText)
	{
		TimeText->SetText(FText::FromString(FString::Printf(TEXT("Ronda %d  ·  %.1f s"), GameMode->RoundNumber, GameMode->GetRoundTime())));
	}

	if (ScenarioText)
	{
		const FString Label = GameMode->GetCurrentScenarioLabel();
		ScenarioText->SetText(FText::FromString(FString::Printf(TEXT("Escenario: %s"), *Label)));
		ScenarioText->SetVisibility(Label.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}

	if (StateText)
	{
		if (const ASomniCoreNPC* Core = GameMode->GetCore())
		{
			FLinearColor StateColor = Core->ColorTranquilo;
			if (Core->GetCoreState() == ESomniCoreState::Alerta)
			{
				StateColor = Core->ColorAlerta;
			}
			else if (Core->GetCoreState() == ESomniCoreState::Panico)
			{
				StateColor = Core->ColorPanico;
			}
			StateText->SetText(FText::FromString(FString::Printf(TEXT("Núcleo: %s"), *Core->GetCoreStateName())));
			StateText->SetColorAndOpacity(FSlateColor(StateColor));
		}
	}

	if (StatusText)
	{
		const ASomniHunterAI* Hunter = GameMode->GetHunter();
		const ASomniPlayerController* PlayerController = Cast<ASomniPlayerController>(GetOwningPlayer());
		const bool bOverhead = PlayerController && PlayerController->IsOverheadView();
		const bool bSlowMotion = PlayerController && PlayerController->IsSlowMotion();

		FString HunterLabel = TEXT("OFF");
		if (Hunter && Hunter->IsHunting())
		{
			const float Wait = Hunter->GetRemainingStartDelay();
			HunterLabel = Wait > 0.f ? FString::Printf(TEXT("ON (arranca en %.1f s)"), Wait) : FString(TEXT("ON"));
		}

		StatusText->SetText(FText::FromString(FString::Printf(
			TEXT("Cazador: %s   Cámara: %s   Cámara lenta: %s   Depuración: %s"),
			*HunterLabel,
			bOverhead ? TEXT("Cenital") : TEXT("Jugador"),
			bSlowMotion ? TEXT("ON") : TEXT("OFF"),
			SomniDebug::IsEnabled() ? TEXT("ON") : TEXT("OFF"))));
	}

	if (MessageText)
	{
		const FString Message = GameMode->GetCurrentMessage();
		MessageText->SetText(FText::FromString(Message));
		MessageText->SetVisibility(Message.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
}
