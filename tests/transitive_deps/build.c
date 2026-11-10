// tests if stale dependencies behind up to date dependencies are rebuilt
#include <unistd.h>

#define MAKEARGS_IMPLEMENTATION
#include "../../makeargs.c"

void low()
{
	system("cp in.txt low.txt");
}

void mid()
{
	system("cp low.txt mid.txt");
}

void top()
{
	system("cp mid.txt top.txt");
}

#define OUT "output"

void snap()
{
	system("rm -f low.txt mid.txt top.txt " OUT);
	system("touch " OUT);

	{
		system("printf 'builds everything:\n' >>" OUT);
		char cmd[1024];
		snprintf(cmd, sizeof(cmd), "%s top >> " OUT " 2>&1", makeargs_get("self"));
		system(cmd);
	}

	{
		system("printf 'everything is built (does nothing):\n' >>" OUT);
		char cmd[1024];
		snprintf(cmd, sizeof(cmd), "%s top >> " OUT " 2>&1", makeargs_get("self"));
		system(cmd);
	}

	sleep(1);
	system("touch in.txt");
	{
		system("printf 'in.txt was touched (rebuilds the whole chain):\n' >>" OUT);
		char cmd[1024];
		snprintf(cmd, sizeof(cmd), "%s top >> " OUT " 2>&1", makeargs_get("self"));
		system(cmd);
	}

	sleep(1);
	system("touch low.txt");
	{
		system("printf 'low.txt was touched (rebuilds from mid):\n' >>" OUT);
		char cmd[1024];
		snprintf(cmd, sizeof(cmd), "%s top >> " OUT " 2>&1", makeargs_get("self"));
		system(cmd);
	}

	system("diff " OUT " expected");
}

void save()
{
	snap();
	system("cp " OUT " expected");
}

int main(const int argc, const char** argv)
{
	makeargs_add_target(top, .output = "top.txt", MAKEARGS_DEPS("mid.txt"));
	makeargs_add_target(mid, .output = "mid.txt", MAKEARGS_DEPS("low.txt"));
	makeargs_add_target(low, .output = "low.txt", MAKEARGS_DEPS("in.txt"));
	makeargs_add_target(snap, .description = "saves test output");
	makeargs_add_target(save, .description = "saves output to expected");
	makeargs_nocolor = 1;
	makeargs_set("self", argv[0]);

	MAKEARGS(argc, argv);
	return 0;
}
