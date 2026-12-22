/*
Checks that the language of the settings is used, whatever the system's language is,
and that it can be changed while the game is running.

usage: languagetest --conf=FILE
*/
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "cstring.h"
#include "lconfig.h"
#include "translate.h"
#include "usmisc.h"

static int failures = 0;

static void check(const char *language, const char *text, const char *expected)
{
	const char *result = translate(text);
	bool ok = strcmp(result, expected) == 0;
	fprintf(stderr, "%s %s: %s -> %s\n", ok ? "ok  " : "FAIL", language, text, result);
	if(!ok) failures++;
}

int main(int argc, char *argv[])
{
	shared_main(argc, argv);
	for(int i = 0; i < 2; i++)
	{
		theMainConfig->setValue("user_interface", "language", "de_DE");
		update_shared_configuration();
		check("de_DE", "Career", "Karriere");
		check("de_DE", "Length", "L\344nge"); //ISO 8859-1, like the font
		check("de_DE", "Pine trees", "Kiefern");

		//All other languages, and the letters that the font doesn't have
		const char *others[][3] = {{"fr_FR", "Length", "Longueur"}, {"hu_HU", "Weather", "Id\365j\341r\341s"},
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
		const char *result = translatePlural(" [%d player selected]", " [%d players selected]", number);
		bool ok = strcmp(result, " [%d Spieler ausgew\344hlt]") == 0;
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
