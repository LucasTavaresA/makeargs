#define MAKEARGS_IMPLEMENTATION
#include "../../makeargs.c"
#define BT_IMPLEMENTATION
#include "../../bt/bt.c"

#define OUT "output"

void snap()
{
	bt_systemf("%s foo > " OUT " 2>&1", makeargs_get("self"));
	system("diff " OUT " expected");
}

void save()
{
	snap();
	system("cp " OUT " expected");
}

int main(const int argc, const char** argv)
{
	makeargs_add_target(save);
	makeargs_add_target(snap);
	makeargs_color.state = MAKEARGS_COLOR_OFF;
	makeargs_set("self", argv[0]);

	MAKEARGS(argc, argv);
	return 0;
}
