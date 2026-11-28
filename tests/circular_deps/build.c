#define MAKEARGS_IMPLEMENTATION
#include "../../makeargs.c"
#define BT_IMPLEMENTATION
#include "../../bt/bt.c"

void builda() {}
void buildb() {}
void buildc() {}

#define OUT "output"

void snap()
{
	bt_systemf("%s builda > " OUT " 2>&1", makeargs_get("self"));
	bt_systemf("%s buildb >> " OUT " 2>&1", makeargs_get("self"));
	bt_systemf("%s buildc >> " OUT " 2>&1", makeargs_get("self"));
	system("diff " OUT " expected");
}

void save()
{
	snap();
	system("cp " OUT " expected");
}

int main(const int argc, const char** argv)
{
	makeargs_add_target(builda, .output = "a", MAKEARGS_DEPS("b"));
	makeargs_add_target(buildb, .output = "b", MAKEARGS_DEPS("c"));
	makeargs_add_target(buildc, .output = "c", MAKEARGS_DEPS("a"));
	makeargs_add_target(snap, .description = "saves test output");
	makeargs_add_target(save, .description = "saves output to expected");
	makeargs_color.state = MAKEARGS_COLOR_OFF;
	makeargs_set("self", argv[0]);

	MAKEARGS(argc, argv);
	return 0;
}
