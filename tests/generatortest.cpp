/*
Creates random tracks, and checks that a computer player can finish most of them.

usage: generatortest --conf=FILE [FIRST LAST [SIZE [STUNTS [THEME]]]]
*/
#include <cstdio>
#include <cstdlib>

#include "trackgenerator.h"
#include "usmisc.h"

int main(int argc, char *argv[])
{
	shared_main(argc, argv);
	unsigned int first = argc > 2 ? atoi(argv[2]) : 1, last = argc > 3 ? atoi(argv[3]) : 14;
	CTrackGenerator::SOptions options;
	options.size = argc > 4 ? atoi(argv[4]) : 0;
	options.stunts = argc > 5 ? atof(argv[5]) : 0.5;

	if(argc > 6) options.theme = CTrackGenerator::SOptions::eTheme(atoi(argv[6]));

	int created = 0, finished = 0;
	for(unsigned int seed = first; seed <= last; seed++)
	{
		CTrackGenerator generator;
		if(!generator.generate(seed, options))
		{
			fprintf(stderr, "%u: no way back\n", seed);
			continue;
		}
		created++;
		CString name = CString("tracks/random") + CString(seed) + ".track";
		if(!generator.save(name))
		{
			fprintf(stderr, "FAIL: can't save\n");
			return 1;
		}
		float time = CTrackGenerator::test(name, 400.0);
		if(time > 0.0) finished++;
		fprintf(stderr, "%u: %d tiles, %.1f s\n", seed, generator.getLength(), time);
	}
	fprintf(stderr, "%d created, %d can be finished\n", created, finished);
	return finished > 0 && finished >= created / 2 ? 0 : 1;
}
