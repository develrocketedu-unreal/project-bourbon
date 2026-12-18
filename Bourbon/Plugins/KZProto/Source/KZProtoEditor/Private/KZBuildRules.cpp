#include "KZPipeline.h"

#include "HAL/FileManager.h"
#include "Internationalization/Regex.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include <filesystem>

namespace KZ
{
	// Mask comments and unrelated literals without changing the source offsets.
	static FString MaskBuildRules(const FString& Source)
	{
		FString Code = Source;

		const FRegexPattern Tokens(TEXT(R"cs(//[^\r\n]*|/\*[\s\S]*?\*/|@"(?:""|[^"])*"|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*')cs"));

		FRegexMatcher Match(Tokens, Source);

		while (Match.FindNext())
		{
			const int32 Start = Match.GetMatchBeginning();

			if (Match.GetCaptureGroup(0) == TEXT("\"KZProto\""))
			{
				continue;
			}

			const TCHAR Mask = Source[Start] == '/' ? ' ' : '_';

			for (int32 Index = Start; Index < Match.GetMatchEnding(); ++Index)
			{
				Code[Index] = Mask;
			}
		}

		return Code;
	}

	bool EnsureRuntimeDependency(const FString& ModuleDir, const FString& Module, bool& bAdded, FString& ErrorMessage)
	{
		bAdded = false;

		const FString Path = FPaths::ConvertRelativePathToFull(ModuleDir / FString::Printf(TEXT("%s.Build.cs"), *Module));

		TArray<uint8> OriginalArray;

		if (!FFileHelper::LoadFileToArray(OriginalArray, *Path) || OriginalArray.IsEmpty())
		{
			ErrorMessage = FString::Printf(TEXT("Could not read the game module rules: %s"), *Path);

			return false;
		}

		FString Source;
		FFileHelper::BufferToString(Source, OriginalArray.GetData(), OriginalArray.Num());

		const FString Code = MaskBuildRules(Source);
		const FRegexPattern Dependency(TEXT(R"cs(\b(?:Public|Private)DependencyModuleNames\s*\.\s*Add(?:Range)?\s*\([^;]*?"KZProto"\s*[,}\])])cs"));

		FRegexMatcher Existing(Dependency, Code);

		if (Existing.FindNext())
		{
			return true;
		}

		// Only edit the standard Unreal module constructor, never a helper or a conditional block.
		const FString Constructor = FString::Printf(
			TEXT(R"cs((?m)^([ \t]*)public\s+%s\s*\(\s*ReadOnlyTargetRules\s+(\w+)\s*\)\s*:\s*base\s*\(\s*\2\s*\)\s*\{)cs"), *Module);
		const FRegexPattern Signature(Constructor);
		FRegexMatcher Match(Signature, Code);

		ErrorMessage = FString::Printf(TEXT("Could not safely update %s\nAdd PublicDependencyModuleNames.Add(\"KZProto\"); to the module constructor and retry."), *Path);

		if (!Match.FindNext())
		{
			return false;
		}

		const int32 Offset = Match.GetMatchEnding();
		const FString Indent = Match.GetCaptureGroup(1);

		if (Match.FindNext() || IFileManager::Get().IsReadOnly(*Path))
		{
			return false;
		}

		// Round-trip before writing so an unsupported encoding cannot damage user code.
		const bool bBom = OriginalArray.Num() >= 3 && OriginalArray[0] == 0xef && OriginalArray[1] == 0xbb && OriginalArray[2] == 0xbf;
		const int32 Skip = bBom ? 3 : 0;
		const FTCHARToUTF8 Utf8(*Source);

		if (Utf8.Length() != OriginalArray.Num() - Skip || FMemory::Memcmp(Utf8.Get(), OriginalArray.GetData() + Skip, Utf8.Length()) != 0)
		{
			return false;
		}

		const FString Newline = Source.Contains(TEXT("\r\n")) ? TEXT("\r\n") : TEXT("\n");
		const FString Unit = Indent.StartsWith(TEXT(" ")) ? Indent : TEXT("\t");

		FString Line = FString::Printf(TEXT("%s%s%sPublicDependencyModuleNames.Add(\"KZProto\");"), *Newline, *Indent, *Unit);

		if (Offset < Source.Len() && Source[Offset] != '\r' && Source[Offset] != '\n')
		{
			Line.Append(Newline);
		}

		Source.InsertAt(Offset, Line);

		// Replace atomically only if the on-disk file still matches the one we parsed.
		const FString Temp = FString::Printf(TEXT("%s.%s.tmp"), *Path, *FGuid::NewGuid().ToString());
		const auto Encoding = bBom ? FFileHelper::EEncodingOptions::ForceUTF8 : FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM;

		TArray<uint8> OutCurrentArray;
		if (FFileHelper::SaveStringToFile(Source, *Temp, Encoding) && FFileHelper::LoadFileToArray(OutCurrentArray, *Path) && OutCurrentArray == OriginalArray)
		{
			std::error_code Result;
			std::filesystem::rename(*Temp, *Path, Result);

			if (!Result)
			{
				bAdded = true;
				ErrorMessage.Reset();

				return true;
			}
		}

		IFileManager::Get().Delete(*Temp);

		return false;
	}
}
