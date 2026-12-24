#include "BBProtoModule.h"

DEFINE_LOG_CATEGORY(LogBBProto);

void FBBProtoModule::StartupModule()
{
	UE_LOG(LogBBProto, Log, TEXT("BBProto module started."));
}

void FBBProtoModule::ShutdownModule() { }

IMPLEMENT_MODULE(FBBProtoModule, BBProto)
