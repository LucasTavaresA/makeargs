// tests if stale dependencies behind up to date dependencies are rebuilt
#include <unistd.h>

#define MAKEARGS_IMPLEMENTATION
#include "../../makeargs.c"
#define BT_IMPLEMENTATION
#include "../../bt/bt.c"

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

void build_top()
{
	bt_systemf("%s top >> " OUT " 2>&1", makeargs_get("self"));
}

void snap()
{
	system("rm -f low.txt mid.txt top.txt " OUT);
	system("touch " OUT);

	system("printf 'builds everything:\n' >>" OUT);
	build_top();

	system("printf 'everything is built (does nothing):\n' >>" OUT);
	build_top();

	sleep(1);
	system("touch in.txt");
	system("printf 'in.txt was touched (rebuilds the whole chain):\n' >>" OUT);
	build_top();

	sleep(1);
	system("touch low.txt");
	system("printf 'low.txt was touched (rebuilds from mid):\n' >>" OUT);
	build_top();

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
	makeargs_color.state = MAKEARGS_COLOR_OFF;
	makeargs_set("self", argv[0]);

	MAKEARGS(argc, argv);
	return 0;
}
