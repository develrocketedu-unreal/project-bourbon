#include "KZProtoModule.h"

#include "Logging/LogMacros.h"

DEFINE_LOG_CATEGORY_STATIC(LogKZProto, Log, All);

void FKZProtoModule::StartupModule()
{
	UE_LOG(LogKZProto, Log, TEXT("KZProto module started."));
}

void FKZProtoModule::ShutdownModule() { }

IMPLEMENT_MODULE(FKZProtoModule, KZProto)
