#include "Modules/ModuleManager.h"
#include "S47Startup.h"
#include "S47AlienPathWorld.h"

class FSignal47Module final : public FDefaultGameModuleImpl
{
public:
	virtual void StartupModule() override { S47Startup::Initialize(); }
	virtual void ShutdownModule() override { FS47AlienPathWorld::ShutdownAudit(); S47Startup::Shutdown(); }
};

IMPLEMENT_PRIMARY_GAME_MODULE(FSignal47Module, Signal47, "Signal47");
