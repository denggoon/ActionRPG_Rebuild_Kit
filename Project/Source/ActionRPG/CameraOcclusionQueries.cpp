#include "CameraOcclusionComponent.h"
#include "CameraOcclusionZone.h"
#include "Components/MeshComponent.h"

void UCameraOcclusionComponent::BeginQueryFrame() const
{
	if (_queryFrame != GFrameCounter)
	{
		_queryFrame = GFrameCounter;
		_traceResults.Reset();
		_supportFrameCache.Reset();
		_traceQueryCount = 0;
	}
}

void UCameraOcclusionComponent::RefreshZones()
{
	if (_zoneEnabled > .5F)
	{
		_zones = ACameraOcclusionZone::GetActiveZones(GetWorld());
	}
	else
	{
		_zones.Reset();
	}
}
