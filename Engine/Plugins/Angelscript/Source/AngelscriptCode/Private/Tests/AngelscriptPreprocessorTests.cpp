#include "Preprocessor/AngelscriptPreprocessor.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAngelscriptPreprocessorDirectivesTest,
	"Angelscript.CppTests.Preprocessor.DirectivesInCommentsAndStrings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter);

bool FAngelscriptPreprocessorDirectivesTest::RunTest(const FString& Parameters)
{
	FAngelscriptPreprocessor Preprocessor;
	Preprocessor.PreprocessorFlags.Add(TEXT("EDITOR"), false);
	FAngelscriptPreprocessor::FFile File;
	File.Module = MakeShared<FAngelscriptModuleDesc>();
	File.RawCode = TEXT(
		"// Visible documentation\n"
		"#if EDITOR\n"
		"// #endif\n"
		"/* #else\n"
		"#if EDITOR */\n"
		"const FString Hidden = \"\\\"#endif /*\";\n"
		"#if !EDITOR\n"
		"class HiddenClass {}\n"
		"#endif\n"
		"#else\n"
		"class VisibleClass {}\n"
		"#endif\n"
		"const FString Message = \"#endif\";\n");
	const int32 OriginalLength = File.RawCode.Len();

	Preprocessor.ParseIntoChunks(File);

	TestFalse(TEXT("Only real directives affect nesting"), Preprocessor.bHasError);
	TestEqual(TEXT("Source offsets are preserved"), File.RawCode.Len(), OriginalLength);
	TestFalse(TEXT("Excluded text is masked"), File.RawCode.Contains(TEXT("Hidden")));
	TestTrue(TEXT("The active string is unchanged"), File.RawCode.Contains(TEXT("\"#endif\"")));
	for (const auto& Chunk : File.ChunkedCode)
	{
		if (Chunk.Type == FAngelscriptPreprocessor::EChunkType::Class)
		{
			TestTrue(TEXT("The else branch is active"), Chunk.Content.Contains(TEXT("VisibleClass")));
			TestEqual(TEXT("Class line"), Chunk.FileLineNumber, 11);
			TestEqual(TEXT("Class documentation"), Chunk.Comment, FString(TEXT("// Visible documentation")));
			return true;
		}
	}
	AddError(TEXT("Missing class in the active branch"));
	return false;
}

#endif
