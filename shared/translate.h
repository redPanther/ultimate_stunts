/***************************************************************************
                          translate.h  -  Texts in the language of the player
                             -------------------
    copyright            : (C) 2026 by the Ultimate Stunts developers
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef TRANSLATE_H
#define TRANSLATE_H

#include "cstring.h"

/*
Reads the same files as gettext (data/lang/LANGUAGE/LC_MESSAGES/ultimatestunts.mo), but
without needing the locales of the operating system: with gettext, the choice of a
language had no effect if the system didn't know it.

The source code contains English texts. They are used if there is no translation.
*/

//The text in the current language, in ISO 8859-1 like the font. It is never deleted.
//(The compiler checks formats with it like the original ones.)
[[gnu::format_arg(1)]] const char *translate(const char *text);
[[gnu::format_arg(1), gnu::format_arg(2)]] const char *translatePlural(const char *one, const char *many, unsigned long number);

//language: e.g. "de_DE", "en", or "system". folder: contains a folder for every language.
//Can be used again at any time.
void setLanguage(const CString &language, const CString &folder);

//Two letters: what is really used now, e.g. "en" if there is no translation
CString getCurrentLanguage();

#define _(String) translate(String)
#define N_(String) String //translated later
#define NN_(One, Many, Number) translatePlural(One, Many, Number)

#endif
