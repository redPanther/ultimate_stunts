/*
Checks that the language of the settings is used, whatever the system's language is,
and that it can be changed while the game is running.

usage: languagetest --conf=FILE
*/
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#ifdef _WIN32
#include <io.h>
#endif

#include "cfile.h"
#include "cstring.h"
#include "lconfig.h"
#include "translate.h"
#include "usmisc.h"
#include "utf8.h"

static int failures = 0;

static void check(const char *language, const char *text, const char *expected)
{
	const char *result = translate(text);
	bool ok = strcmp(result, expected) == 0;
	fprintf(stderr, "%s %s: %s -> %s\n", ok ? "ok  " : "FAIL", language, text, result);
	if(!ok) failures++;
}

static void expect(bool ok, const char *what)
{
	fprintf(stderr, "%s %s\n", ok ? "ok  " : "FAIL", what);
	if(!ok) failures++;
}

static void testCharacters()
{
	const CString text = "aé€😀";
	std::vector<unsigned int> codes;
	for(size_t pos = 0; pos < text.length();) codes.push_back(utf8Next(text, pos));
	expect(codes == std::vector<unsigned int>{'a', 0xE9, 0x20AC, 0x1F600}, "reading characters of 1 to 4 bytes");
	std::string again;
	for(unsigned int code : codes) utf8Append(again, code);
	expect(again == text, "writing them");
	expect(utf8Length(text) == 4 && utf8Left(text, 2) == "aé" && utf8Right(text, 2) == "€😀" &&
			utf8Left(text, 9) == text && utf8Right(text, 9) == text,
		"cutting between characters");
	expect(utf8Repair("J\374rgen") == "Jürgen" && utf8Repair("Jürgen") == "Jürgen", "names of older versions");
	expect(utf8Length("\303") == 1 && utf8Length("\300\200") == 2 && utf8Length("\355\240\200") == 3, "invalid bytes");
}

//Names that no single character set of Windows contains
static void testFileNames()
{
	const CString dir = "Jürgen Ő Юрий/", file = dir + "Rennstrecke ß.txt";
	expect(makeDir(dir) && dirExists(dir), "making a folder");
	{
		CFile f(file, true);
		f.writel(CString("x"));
	}
	expect(fileExists(file), "making a file");
	std::vector<CString> content = getDirContents(dir, ".txt");
	expect(content.size() == 1 && content[0] == "Rennstrecke ß.txt", "reading the folder");
#ifdef _WIN32
	expect(_waccess(L"J\u00FCrgen \u0150 \u042E\u0440\u0438\u0439/Rennstrecke \u00DF.txt", 0) == 0, "the name in Windows");
#endif
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);
	testCharacters();
	testFileNames();
	for(int i = 0; i < 2; i++)
	{
		theMainConfig->setValue("user_interface", "language", "de_DE");
		update_shared_configuration();
		check("de_DE", "Career", "Karriere");
		check("de_DE", "Length", "Länge");
		check("de_DE", "Pine trees", "Kiefern");

		//All other languages
		const char *others[][3] = {{"fr_FR", "Length", "Longueur"}, {"hu_HU", "Weather", "Időjárás"},
			{"nl_NL", "Length", "Lengte"}, {"pt_BR", "Career", "Carreira"}};
		for(const auto &o : others)
		{
			theMainConfig->setValue("user_interface", "language", o[0]);
			update_shared_configuration();
			check(o[0], o[1], o[2]);
		}

		theMainConfig->setValue("user_interface", "language", "en");
		update_shared_configuration();
		check("en", "Career", "Career");
		check("en", "Length", "Length");
	}
	//The number decides about the text
	theMainConfig->setValue("user_interface", "language", "de_DE");
	update_shared_configuration();
	for(int number : {0, 1, 2})
	{
		const char *result = translatePlural("Waiting for %d remaining player to join", "Waiting for %d remaining players to join", number);
		bool ok = strcmp(result, "Warte noch auf %d Spieler") == 0;
		fprintf(stderr, "%s de_DE, %d: %s\n", ok ? "ok  " : "FAIL", number, result);
		if(!ok) failures++;
	}

	//Everything else follows the system
	theMainConfig->setValue("user_interface", "language", "system");
	const char *systems[][2] = {{"de_AT.UTF-8", "Karriere"}, {"en_US.UTF-8", "Career"}, {"C", "Career"},
		{"xx_YY", "Career"}, {"de", "Karriere"}};
	for(const auto &s : systems)
	{
#ifdef _WIN32
		_putenv_s("LC_ALL", s[0]);
#else
		setenv("LC_ALL", s[0], 1);
#endif
		update_shared_configuration();
		check(s[0], "Career", s[1]);
	}
	return failures == 0 ? 0 : 1;
}
