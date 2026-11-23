#pragma once
#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "TODColorSurface.generated.h"

DECLARE_DELEGATE_ThreeParams(FTODSurfaceChanged, float, float, float);

UCLASS()
class ACTIONRPG_API UTODColorSurface : public UWidget
{
	GENERATED_BODY()
public:
	float _hue = 0;
	float _saturation = 1;
	float _value = 1;
	bool _hueStrip = false;
	FTODSurfaceChanged _changed;
	void SetHSV(float const hue, float const saturation, float const value);
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void ReleaseSlateResources(bool const children) override;
private:
	TSharedPtr<SWidget> _surface;
};
