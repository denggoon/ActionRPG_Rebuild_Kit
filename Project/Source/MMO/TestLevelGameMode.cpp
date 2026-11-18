#include "TestLevelGameMode.h"
#include "TestLevelCharacter.h"

ATestLevelGameMode::ATestLevelGameMode()
{
	DefaultPawnClass = ATestLevelCharacter::StaticClass();
}
