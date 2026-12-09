#ifndef MAKEARGS_FREESTANDING
#	include <stdio.h>
#	include <stdlib.h>
#	include <stdbool.h>
#	include <string.h>
#	include <errno.h>
#	include <sys/stat.h>
#	include <sys/types.h>
#	include <time.h>

#	ifdef _WIN32
#		include <io.h>
#		include <shlwapi.h>
#		ifdef _MSC_VER
#			pragma comment(lib, "Shlwapi.lib")
#			define _Static_assert static_assert
#		endif
#		define STAT_STRUCT __stat64
#		define STAT_FUNC _stat64
#	else
#		include <fnmatch.h>
#		include <glob.h>
#		define STAT_STRUCT stat
#		define STAT_FUNC stat
#	endif
#endif

#ifndef MAKEARGS_DEF
#	define MAKEARGS_DEF static inline
#endif

/// prints the help message.
/// lists all targets and their description.
MAKEARGS_DEF void makeargs_help(const char* argv0);

/// Lists all targets and their information.
MAKEARGS_DEF void makeargs_list(void);

/// returns the value of a variable.
/// halts if the variable is not found.
MAKEARGS_DEF char* makeargs_get(const char* name);

/// appends a to a variable, also returns its pointer.
/// halts if the variable is not found.
/// halts if the appended variable is too long.
MAKEARGS_DEF char* makeargs_append(const char* name, const char* suffix);

/// sets a variable.
/// halts if you have too many variables.
/// halts if the variable name or value is too long.
MAKEARGS_DEF void makeargs_set(const char* name, const char* value);

/// sets a variable from a env variable, like "NAME=value".
/// halts if you have too many variables.
/// halts if the variable name or value is too long.
MAKEARGS_DEF void makeargs_set_from_var(const char* var);

/// sets all the variables based on the environment variables.
/// halts if you have too many variables.
/// halts if the variable name or value is too long.
MAKEARGS_DEF void makeargs_getenv(void);

/// returns true if the output is newer than the dependencies.
/// returns true if the output is "" or the file doesnt exist.
/// halts on unexpected stat() fails.
MAKEARGS_DEF bool makeargs_needs_rebuild(const char* output,
																				 const size_t deps_count,
																				 const char* const deps[]);

/// sets custom and builtin flags based on the command line arguments.
/// halts with DEFAULT_TARGET() if -h or --help is specified.
/// returns the last index or the index after MAKEARGS_SEPARATOR.
MAKEARGS_DEF size_t makeargs_set_flags(const size_t argc, const char** argv);

/// sets all the variables based on the command line arguments.
/// halts if you have too many variables.
/// halts if the variable name or value is too long.
/// returns the last index or the index after MAKEARGS_SEPARATOR.
MAKEARGS_DEF size_t makeargs_set_vars(const size_t argc, const char** argv);

/// runs the targets based on the command line arguments.
/// prints the help message if no target is specified.
/// skips all arguments with '='.
/// returns the last index or the index after MAKEARGS_SEPARATOR.
MAKEARGS_DEF size_t makeargs_run_targets(const size_t argc, const char** argv);

#ifdef __clang__
#	define MAKEARGS__IGNORE_INIT_OVERRIDES(...)                         \
		do                                                                 \
		{                                                                  \
			_Pragma("clang diagnostic push");                                \
			_Pragma("clang diagnostic ignored \"-Winitializer-overrides\""); \
			__VA_ARGS__;                                                     \
			_Pragma("clang diagnostic pop");                                 \
		} while (0)
#elif defined(__GNUC__)
#	define MAKEARGS__IGNORE_INIT_OVERRIDES(...)               \
		do                                                       \
		{                                                        \
			_Pragma("GCC diagnostic push");                        \
			_Pragma("GCC diagnostic ignored \"-Woverride-init\""); \
			__VA_ARGS__;                                           \
			_Pragma("GCC diagnostic pop");                         \
		} while (0)
#else
#	define MAKEARGS__IGNORE_INIT_OVERRIDES(...) __VA_ARGS__
#endif

/// Adds a target.
/// First argument is the target function.
/// The rest is put inside a compound literal to construct a makeargs__target_t.
///
/// You can override the default values like this:
///
/// makeargs_add_target(target_func, .output = "foo.o", .description = "bar").
#define makeargs_add_target(target, ...)                   \
	MAKEARGS__IGNORE_INIT_OVERRIDES(makeargs__add_target(    \
			(makeargs__target_t){.name = #target,                \
													 .function = target,             \
													 .description = "",              \
													 .output = "",                   \
													 .deps_count = 0,                \
													 .deps = {NULL},                 \
													 .visit = {MAKEARGS__UNVISITED}, \
													 __VA_ARGS__}))

#ifdef MAKEARGS_IMPLEMENTATION
/// makeargs will stop parsing at this separator
#	ifndef MAKEARGS_SEPARATOR
#		define MAKEARGS_SEPARATOR "--"
#	endif

/// function to call when no target is specified or when a unknown target is specified.
#	ifndef MAKEARGS_DEFAULT_TARGET
#		define MAKEARGS_DEFAULT_TARGET makeargs_help
#	endif

/// MAKEARGS_TARGETS is deprecated, use makeargs_add_target() instead
#	ifdef MAKEARGS_TARGETS
#		error "MAKEARGS_TARGETS is deprecated, use makeargs_add_target() instead"
#	endif

/// an X macro list of flags
/// MAKEARGS_FLAG_FUNC(func, description, usage, flags...)
/// MAKEARGS_FLAG_BOOL(var, description, usage, flags...)
/// MAKEARGS_FLAG_LIST(list, description, usage, flags...)
/// MAKEARGS_FLAG_SET(var, value, description, usage, flags...)
#	ifndef MAKEARGS_FLAGS
#		define MAKEARGS_FLAGS                                                     \
			MAKEARGS_FLAG_BOOL(makeargs_dry_run, "print without running anything",   \
												 "-n|--dry-run", "-n", "--dry-run")                    \
			MAKEARGS_FLAG_BOOL(makeargs_always_run, "Unconditionally run targets",   \
												 "-B|--always-run", "-B", "--always-run")              \
			MAKEARGS_FLAG_LIST(makeargs_assumed_old, "never remake <target>",        \
												 "-o|--assume-old <target>", "-o", "--assume-old")     \
			MAKEARGS_FLAG_BOOL(makeargs_silent, "Silent mode, don't print anything", \
												 "-s|--silent|--quiet", "-s", "--silent", "--quiet")   \
			MAKEARGS_FLAG_LIST(makeargs_assumed_new, "Act like <target> is new",     \
												 "-W|--assume-new <target>", "-W", "--assume-new")     \
			MAKEARGS_FLAG_FUNC(makeargs_list,                                        \
												 "List all targets and their information",             \
												 "-l|--list", "-l", "--list")                          \
			MAKEARGS_FLAG_SET(makeargs_color.state, MAKEARGS_COLOR_OFF,              \
												"Removes colors from output", "--nocolor",             \
												"--nocolor")
#	endif

/// an X macro list for additional flags
/// MAKEARGS_FLAG_FUNC(func, description, usage, flags...)
/// MAKEARGS_FLAG_BOOL(var, description, usage, flags...)
/// MAKEARGS_FLAG_LIST(list, description, usage, flags...)
/// MAKEARGS_FLAG_SET(var, value, description, usage, flags...)
#	ifndef MAKEARGS_CUSTOM_FLAGS
#		define MAKEARGS_CUSTOM_FLAGS
#	endif

// clang-format off
#define MAKEARGS_EXIT_OK           0
#define MAKEARGS_EXIT_USAGE        64   /* command line usage error */
#define MAKEARGS_EXIT_NOINPUT      66   /* cannot open input */
#define MAKEARGS_EXIT_SOFTWARE     70   /* internal software error */
#define MAKEARGS_EXIT_IOERR        74   /* input/output error */
#define MAKEARGS_EXIT_CONFIG       78   /* configuration error */
// clang-format on

#	ifndef MAKEARGS_STDOUT
#		define MAKEARGS_STDOUT stdout
#	endif

#	ifndef MAKEARGS_STDERR
#		define MAKEARGS_STDERR stderr
#	endif

#	ifndef MAKEARGS_FPRINTF
#		define MAKEARGS_FPRINTF fprintf
#	endif

#	ifndef MAKEARGS_EXIT
#		define MAKEARGS_EXIT exit
#	endif

#	define MAKEARGS_TERM_RESET "\x1b[0m"
#	define MAKEARGS_TERM_RED "\x1b[31m"
#	define MAKEARGS_TERM_GREEN "\x1b[32m"
#	define MAKEARGS_TERM_YELLOW "\x1b[33m"

#	ifndef MAKEARGS_GETENV
#		define MAKEARGS_GETENV getenv
#	endif

typedef struct
{
	enum makeargs__color_e
	{
		MAKEARGS_COLOR_AUTO,
		MAKEARGS_COLOR_ON,
		MAKEARGS_COLOR_OFF,
	} state;
} makeargs_color_t;

#	ifdef MAKEARGS_NOCOLOR
static makeargs_color_t makeargs_color = {MAKEARGS_COLOR_OFF};
#		define MAKEARGS_COLOR_STR(color, str) str
#	else
static makeargs_color_t makeargs_color = {MAKEARGS_COLOR_AUTO};

MAKEARGS_DEF bool makeargs__use_color(void)
{
	if (makeargs_color.state == MAKEARGS_COLOR_AUTO)
	{
		const char* no_color = MAKEARGS_GETENV("NO_COLOR");
		makeargs_color.state = (no_color != NULL && no_color[0] != '\0')
															 ? MAKEARGS_COLOR_OFF
															 : MAKEARGS_COLOR_ON;
	}

	return makeargs_color.state == MAKEARGS_COLOR_ON;
}

#		define MAKEARGS_COLOR_STR(color, str) \
			(makeargs__use_color() ? color str MAKEARGS_TERM_RESET : str)
#	endif

#	define MAKEARGS_PRINT(...)          \
		do                                 \
		{                                  \
			if (!makeargs_silent)            \
				MAKEARGS_FPRINTF(__VA_ARGS__); \
		} while (0)

#	define MAKEARGS_MSG(...) MAKEARGS_PRINT(MAKEARGS_STDOUT, __VA_ARGS__)

#	define MAKEARGS_HALT(status, ...)                                       \
		do                                                                     \
		{                                                                      \
			MAKEARGS_PRINT(MAKEARGS_STDERR,                                      \
										 MAKEARGS_COLOR_STR(MAKEARGS_TERM_RED,                 \
																				MAKEARGS_FIRST(__VA_ARGS__) "\n"), \
										 MAKEARGS_REST(__VA_ARGS__));                          \
			MAKEARGS_EXIT(status);                                               \
		} while (0)

#	define MAKEARGS_ASSERT(status, cond, ...) \
		do                                       \
		{                                        \
			if (!(cond))                           \
			{                                      \
				MAKEARGS_HALT(status, __VA_ARGS__);  \
			}                                      \
		} while (0)

#	define MAKEARGS_FIRST(x, ...) x
#	define MAKEARGS_REST(x, ...) __VA_ARGS__

#	define MAKEARGS_ARGS_ARRAY(type, ...) \
		(type const[])                       \
		{                                    \
			__VA_ARGS__                        \
		}

#	define MAKEARGS_ARGS_ARRAY_COUNTOF(type, ...) \
		MAKEARGS_COUNTOF(((type const[]){__VA_ARGS__}))

#	define MAKEARGS_COUNTOF(x) (sizeof(x) / sizeof(*(x)))

#	define MAKEARGS_PARAM_STR_ARRAY(...)                    \
		MAKEARGS_ARGS_ARRAY_COUNTOF(const char*, __VA_ARGS__), \
				MAKEARGS_ARGS_ARRAY(const char*, __VA_ARGS__)

/// how the targets will be called
#	ifndef MAKEARGS_TARGET_CALL
#		define MAKEARGS_TARGET_CALL(target)      \
			MAKEARGS_MSG("%s()\n", (target)->name); \
			if (!makeargs_dry_run)                  \
				(target)->function();
#	endif

#	ifndef MAKEARGS
#		define MAKEARGS(argc, argv)      \
			makeargs_getenv();              \
			makeargs_set_flags(argc, argv); \
			makeargs_set_vars(argc, argv);  \
			makeargs_run_targets(argc, argv);
#	endif

#	ifndef MAKEARGS_STRLEN
#		define MAKEARGS_STRLEN strlen
#	endif

#	ifndef MAKEARGS_STRCMP
#		define MAKEARGS_STRCMP strcmp
#	endif

#	ifndef MAKEARGS_STRCHR
#		define MAKEARGS_STRCHR strchr
#	endif

#	ifndef MAKEARGS_GLOBMATCH
#		if _WIN32
#			define MAKEARGS_GLOBMATCH(pattern, file, flags) \
				PathMatchSpecA(file, pattern)
#		else
#			define MAKEARGS_GLOBMATCH(pattern, file, flags) \
				fnmatch(pattern, file, flags)
#		endif
#	endif

#	ifndef MAKEARGS_STRCPY
#		define MAKEARGS_STRCPY strcpy
#	endif

#	ifndef MAKEARGS_STRNCPY
#		define MAKEARGS_STRNCPY strncpy
#	endif

#	ifndef MAKEARGS_ENVIRON
#		ifdef _WIN32
extern char** _environ;
#			define MAKEARGS_ENVIRON _environ
#		else
extern char** environ;
#			define MAKEARGS_ENVIRON environ
#		endif
#	endif

/// maximum number of variables that can be set
#	ifndef MAKEARGS_MAX_VARS
#		define MAKEARGS_MAX_VARS 256
#	endif

/// maximum length of a variable name or value
#	ifndef MAKEARGS_VAR_LENGTH
#		define MAKEARGS_VAR_LENGTH 4096
#	endif

static struct
{
	char name[MAKEARGS_VAR_LENGTH];
	char value[MAKEARGS_VAR_LENGTH];
} makeargs_vars[MAKEARGS_MAX_VARS] = {0};
_Static_assert(sizeof(makeargs_vars) < 4 * 1024 * 1024,
							 "makeargs_vars too large!");

static const char* makeargs_assumed_old[MAKEARGS_MAX_VARS];
static size_t makeargs_assumed_old_count = 0;
static const char* makeargs_assumed_new[MAKEARGS_MAX_VARS];
static size_t makeargs_assumed_new_count = 0;

static size_t makeargs_vars_count = 0;
static bool makeargs_dry_run = false;
static bool makeargs_always_run = false;
static bool makeargs_silent = false;

typedef struct
{
	enum makeargs__visit_e
	{
		MAKEARGS__UNVISITED,
		MAKEARGS__VISITING,
		MAKEARGS__VISITED,
	} state;
} makeargs__visit_t;

typedef struct
{
	const char* name;
	void (*function)(void);
	const char* description;
	const char* output;
	size_t deps_count;
	const char* deps[MAKEARGS_MAX_VARS];
	makeargs__visit_t visit;
} makeargs__target_t;

/// Helper macro to define dependencies inside makeargs_add_target().
#	define MAKEARGS_DEPS(...)                                             \
		.deps_count = MAKEARGS_ARGS_ARRAY_COUNTOF(const char*, __VA_ARGS__), \
		.deps = {__VA_ARGS__}

static makeargs__target_t makeargs__targets[MAKEARGS_MAX_VARS];
static size_t makeargs__targets_count = 0;

MAKEARGS_DEF void makeargs__add_target(makeargs__target_t target)
{
	MAKEARGS_ASSERT(
			MAKEARGS_EXIT_CONFIG, makeargs__targets_count < MAKEARGS_MAX_VARS,
			"%s: too many targets, increase MAKEARGS_MAX_VARS!", __func__);

	for (size_t i = 0; i < makeargs__targets_count; i++)
	{
		MAKEARGS_ASSERT(
				MAKEARGS_EXIT_CONFIG,
				MAKEARGS_STRCMP(makeargs__targets[i].name, target.name) != 0,
				"%s: target '%s' is already defined!", __func__, target.name);
	}

	makeargs__targets[makeargs__targets_count++] = target;
}

MAKEARGS_DEF void makeargs_help(const char* argv0)
{
	MAKEARGS_MSG("Usage: %s [", argv0);
	const char* sep = "";

	for (size_t i = 0; i < makeargs__targets_count; i++)
	{
		MAKEARGS_MSG("%s%s", sep, makeargs__targets[i].name);
		sep = "|";
	}

	MAKEARGS_MSG("]\n");

	for (size_t i = 0; i < makeargs__targets_count; i++)
	{
		MAKEARGS_MSG("  %-30s %s\n", makeargs__targets[i].name,
								 makeargs__targets[i].description);
	}

	MAKEARGS_MSG("\nFlags:\n");
#	define MAKEARGS_FLAG_DESCRIBE(description, usage) \
		MAKEARGS_MSG("  %-30s %s\n", usage, description);

#	define MAKEARGS_FLAG_LIST(list, description, usage, ...) \
		MAKEARGS_FLAG_DESCRIBE(description, usage)
#	define MAKEARGS_FLAG_BOOL(var, description, usage, ...) \
		MAKEARGS_FLAG_DESCRIBE(description, usage)
#	define MAKEARGS_FLAG_FUNC(func, description, usage, ...) \
		MAKEARGS_FLAG_DESCRIBE(description, usage)
#	define MAKEARGS_FLAG_SET(var, value, description, usage, ...) \
		MAKEARGS_FLAG_DESCRIBE(description, usage)

	MAKEARGS_FLAGS
	MAKEARGS_CUSTOM_FLAGS
#	undef MAKEARGS_FLAG_FUNC
#	undef MAKEARGS_FLAG_BOOL
#	undef MAKEARGS_FLAG_LIST
#	undef MAKEARGS_FLAG_SET
#	undef MAKEARGS_FLAG_DESCRIBE
}

MAKEARGS_DEF void makeargs_list(void)
{
	for (size_t i = 0; i < makeargs__targets_count; i++)
	{
		makeargs__target_t* t = &makeargs__targets[i];
		MAKEARGS_MSG("%s:\n", t->name);

		if (t->description != NULL && t->description[0] != '\0')
		{
			MAKEARGS_MSG("  Description: %s\n", t->description);
		}

		if (t->output != NULL && t->output[0] != '\0')
		{
			MAKEARGS_MSG("  Output: %s\n", t->output);
		}

		if (t->deps_count > 0)
		{
			MAKEARGS_MSG("  Dependencies: ");
			for (size_t j = 0; j < t->deps_count; j++)
			{
				MAKEARGS_MSG("%s ", t->deps[j]);
			}
			MAKEARGS_MSG("\n");
		}
		MAKEARGS_MSG("\n");
	}

	MAKEARGS_EXIT(MAKEARGS_EXIT_OK);
}

MAKEARGS_DEF char* makeargs_get(const char* name)
{
	for (size_t i = 0; i < makeargs_vars_count; i++)
	{
		if (MAKEARGS_STRCMP(makeargs_vars[i].name, name) == 0)
		{
			return makeargs_vars[i].value;
		}
	}

	MAKEARGS_HALT(MAKEARGS_EXIT_CONFIG, "%s: Variable '%s' not found!", __func__,
								name);
}

MAKEARGS_DEF char* makeargs_append(const char* name, const char* suffix)
{
	char* value = makeargs_get(name);
	size_t value_len = MAKEARGS_STRLEN(value);

	MAKEARGS_ASSERT(
			MAKEARGS_EXIT_CONFIG,
			value_len + MAKEARGS_STRLEN(suffix) < MAKEARGS_VAR_LENGTH,
			"name = \"%s\"\nvalue = \"%s%s\"\n%s: appended variable is too long, increase MAKEARGS_VAR_LENGTH!",
			name, value, suffix, __func__);

	MAKEARGS_STRCPY(value + value_len, suffix);

	return value;
}

MAKEARGS_DEF void makeargs_set(const char* name, const char* value)
{
#	define MAKEARGS_VAR_FMTSTRING "name = \"%s\"\nvalue = \"%s\"\n"
	MAKEARGS_ASSERT(MAKEARGS_EXIT_CONFIG, name[0] != '\0',
									MAKEARGS_VAR_FMTSTRING "%s: variable has no name!", name,
									value, __func__);
	MAKEARGS_ASSERT(MAKEARGS_EXIT_CONFIG, makeargs_vars_count < MAKEARGS_MAX_VARS,
									"%s: too many variables, increase MAKEARGS_MAX_VARS!",
									__func__);
	MAKEARGS_ASSERT(MAKEARGS_EXIT_CONFIG,
									MAKEARGS_STRLEN(name) < MAKEARGS_VAR_LENGTH,
									MAKEARGS_VAR_FMTSTRING
									"%s: variable name too long, increase MAKEARGS_VAR_LENGTH!",
									name, value, __func__);
	MAKEARGS_ASSERT(MAKEARGS_EXIT_CONFIG,
									MAKEARGS_STRLEN(value) < MAKEARGS_VAR_LENGTH,
									MAKEARGS_VAR_FMTSTRING
									"%s: variable value too long, increase MAKEARGS_VAR_LENGTH!",
									name, value, __func__);
#	undef MAKEARGS_VAR_FMTSTRING

	for (size_t i = 0; i < makeargs_vars_count; i++)
	{
		if (MAKEARGS_STRCMP(makeargs_vars[i].name, name) == 0)
		{
			MAKEARGS_STRCPY(makeargs_vars[i].value, value);
			return;
		}
	}

	MAKEARGS_STRCPY(makeargs_vars[makeargs_vars_count].name, name);
	MAKEARGS_STRCPY(makeargs_vars[makeargs_vars_count].value, value);
	makeargs_vars_count++;
}

MAKEARGS_DEF void makeargs_set_from_var(const char* var)
{
	char* eq_pos = MAKEARGS_STRCHR(var, '=');

	if (eq_pos != NULL)
	{
		char name[MAKEARGS_VAR_LENGTH];
		size_t len = eq_pos - var;
		MAKEARGS_STRNCPY(name, var, len);
		name[len] = '\0';
		makeargs_set(name, eq_pos + 1);
	}
}

MAKEARGS_DEF void makeargs_getenv(void)
{
	for (char** env = MAKEARGS_ENVIRON; *env != NULL; env++)
	{
		makeargs_set_from_var(*env);
	}
}

MAKEARGS_DEF bool makeargs__stack_contains(const char* str,
																					 const char** strs,
																					 const size_t amount)
{
	for (size_t i = 0; i < amount; i++)
	{
		if (MAKEARGS_STRCMP(str, strs[i]) == 0)
		{
			return true;
		}
	}

	return false;
}

MAKEARGS_DEF bool makeargs__array_contains(const char* str,
																					 const size_t count,
																					 const char* const array[])
{
	for (size_t i = 0; i < count; i++)
	{
		if (MAKEARGS_STRCMP(str, array[i]) == 0)
		{
			return true;
		}
	}

	return false;
}

#	if _WIN32
// TODO(LucasTA): glob support on windows
typedef struct
{
	size_t gl_pathc;
	char** gl_pathv;
} glob_t;

MAKEARGS_DEF glob_t makeargs__glob_from_strs(const size_t amount,
																						 const char* const* strs)
{
	for (size_t i = 0; i < amount; i++)
	{
		if (MAKEARGS_STRCHR(strs[i], '*') != NULL ||
				MAKEARGS_STRCHR(strs[i], '?') != NULL ||
				MAKEARGS_STRCHR(strs[i], '[') != NULL)
		{
			MAKEARGS_MSG(
					MAKEARGS_COLOR_STR(
							MAKEARGS_TERM_YELLOW,
							"glob patterns not supported on Windows (found '%s'), always rebuilding the targets!\n"),
					strs[i]);
			makeargs_always_run = true;
			break;
		}
	}

	return (glob_t){.gl_pathc = amount, .gl_pathv = (char**)strs};
}

#		define globfree(...)
#	else
MAKEARGS_DEF glob_t makeargs__glob_from_strs(const size_t amount,
																						 const char* const* strs)
{
	glob_t buf = {0};

	for (size_t i = 0; i < amount; i++)
	{
		int flags = (i == 0) ? 0 : GLOB_APPEND;
		glob(strs[i], flags | GLOB_TILDE | GLOB_NOCHECK | GLOB_NOSORT, NULL, &buf);
	}

	return buf;
}
#	endif

MAKEARGS_DEF bool makeargs__build_out(const char* output,
																			const size_t deps_count,
																			const char* const deps[])
{
	if (output[0] == '\0' ||
			makeargs__stack_contains(output, makeargs_assumed_new,
															 makeargs_assumed_new_count))
	{
		return true;
	}

	if (makeargs__stack_contains(output, makeargs_assumed_old,
															 makeargs_assumed_old_count))
	{
		return false;
	}

	glob_t glob = makeargs__glob_from_strs(deps_count, deps);

	bool result = (makeargs_always_run ||
								 makeargs_needs_rebuild(output, glob.gl_pathc,
																				(const char* const*)glob.gl_pathv));

	globfree(&glob);
	return result;
}

MAKEARGS_DEF void makeargs__build_deps(const size_t deps_count,
																			 const char* const deps[])
{
	static const char* makeargs_deps_stack[MAKEARGS_MAX_VARS];
	static size_t makeargs_deps_depth = 0;

	for (size_t i = 0; i < deps_count; ++i)
	{
		for (size_t j = 0; j < makeargs__targets_count; ++j)
		{
			makeargs__target_t* t = &makeargs__targets[j];

			if (t->output[0] == '\0' ||
					MAKEARGS_GLOBMATCH(deps[i], t->output, 0) != 0 ||
					(makeargs__stack_contains(t->output, makeargs_assumed_old,
																		makeargs_assumed_old_count) &&
					 !makeargs__stack_contains(t->output, makeargs_assumed_new,
																		 makeargs_assumed_new_count)))
			{
				continue;
			}

			if (t->visit.state == MAKEARGS__VISITED)
			{
				continue;
			}

			if (t->visit.state == MAKEARGS__VISITING)
			{
				MAKEARGS_PRINT(
						MAKEARGS_STDERR,
						MAKEARGS_COLOR_STR(MAKEARGS_TERM_RED,
															 "%s: Attempt to build circular dependency!\n"),
						__func__);

				for (size_t k = 0; k < makeargs_deps_depth; k++)
				{
					MAKEARGS_PRINT(MAKEARGS_STDERR,
												 MAKEARGS_COLOR_STR(MAKEARGS_TERM_RED, "%s -> "),
												 makeargs_deps_stack[k]);
				}

				MAKEARGS_HALT(MAKEARGS_EXIT_CONFIG, "%s", t->output);
			}

			t->visit.state = MAKEARGS__VISITING;
			MAKEARGS_ASSERT(
					MAKEARGS_EXIT_CONFIG, makeargs_deps_depth < MAKEARGS_MAX_VARS,
					"%s: too many nested dependencies, increase MAKEARGS_MAX_VARS!",
					__func__);
			makeargs_deps_stack[makeargs_deps_depth++] = t->output;
			makeargs__build_deps(t->deps_count, t->deps);

			if (makeargs__build_out(t->output, t->deps_count, t->deps))
			{
				MAKEARGS_TARGET_CALL(t)
			}

			makeargs_deps_depth--;
			t->visit.state = MAKEARGS__VISITED;
		}
	}
}

MAKEARGS_DEF bool makeargs_needs_rebuild(const char* output,
																				 const size_t deps_count,
																				 const char* const deps[])
{
	struct STAT_STRUCT st = {0};

	if (STAT_FUNC(output, &st) < 0)
	{
		if (errno == ENOENT)
		{
			// theres no output, empty "" or file doesnt exist
			return true;
		}

		MAKEARGS_HALT(MAKEARGS_EXIT_IOERR, "could not stat(%s): %s!", output,
									strerror(errno));
	}

	time_t output_time = st.st_mtime;

	for (size_t i = 0; i < deps_count; ++i)
	{
		if (STAT_FUNC(deps[i], &st) < 0)
		{
			MAKEARGS_HALT(MAKEARGS_EXIT_NOINPUT, "could not stat(%s): %s!", deps[i],
										strerror(errno));
		}

		time_t dep_time = st.st_mtime;

		if (difftime(dep_time, output_time) > 0)
		{
			// a dependency is newer than the output
			return true;
		}
	}

	return false;
}

// NOTE(LucasTA): annoying macro to skip the next argument on list flags
MAKEARGS_DEF void makeargs__skip_if_list_flag(const char** argv, size_t* i)
{
#	define MAKEARGS_FLAG_BOOL(...)
#	define MAKEARGS_FLAG_FUNC(...)
#	define MAKEARGS_FLAG_SET(...)
#	define MAKEARGS_FLAG_LIST(list, description, usage, ...)                   \
		else if (makeargs__array_contains(argv[*i],                               \
																			MAKEARGS_PARAM_STR_ARRAY(__VA_ARGS__))) \
		{                                                                         \
			(*i)++;                                                                 \
		}

	if (0)
	{
	}
	MAKEARGS_FLAGS
	MAKEARGS_CUSTOM_FLAGS
#	undef MAKEARGS_FLAG_FUNC
#	undef MAKEARGS_FLAG_BOOL
#	undef MAKEARGS_FLAG_LIST
#	undef MAKEARGS_FLAG_SET
}

MAKEARGS_DEF size_t makeargs_set_flags(const size_t argc, const char** argv)
{
	size_t i = 1;

	while (i < argc)
	{
		if (MAKEARGS_STRCMP(argv[i], MAKEARGS_SEPARATOR) == 0)
		{
			return i + 1;
		}
		else if ((MAKEARGS_STRCMP(argv[i], "-h") == 0) ||
						 (MAKEARGS_STRCMP(argv[i], "--help") == 0))
		{
			MAKEARGS_DEFAULT_TARGET(argv[0]);
			MAKEARGS_EXIT(MAKEARGS_EXIT_OK);
		}
#	define MAKEARGS_FLAG_FUNC(func, description, usage, ...)                   \
		else if (makeargs__array_contains(argv[i],                                \
																			MAKEARGS_PARAM_STR_ARRAY(__VA_ARGS__))) \
		{                                                                         \
			func();                                                                 \
		}
#	define MAKEARGS_FLAG_SET(var, value, description, usage, ...)              \
		else if (makeargs__array_contains(argv[i],                                \
																			MAKEARGS_PARAM_STR_ARRAY(__VA_ARGS__))) \
		{                                                                         \
			var = value;                                                            \
		}
#	define MAKEARGS_FLAG_BOOL(var, description, usage, ...)                    \
		else if (makeargs__array_contains(argv[i],                                \
																			MAKEARGS_PARAM_STR_ARRAY(__VA_ARGS__))) \
		{                                                                         \
			var = true;                                                             \
		}
#	define MAKEARGS_FLAG_LIST(list, description, usage, ...)                   \
		else if (makeargs__array_contains(argv[i],                                \
																			MAKEARGS_PARAM_STR_ARRAY(__VA_ARGS__))) \
		{                                                                         \
			MAKEARGS_ASSERT(MAKEARGS_EXIT_CONFIG, list##_count < MAKEARGS_MAX_VARS, \
											"%s: too many files %s, increase MAKEARGS_MAX_VARS!",   \
											__func__, #list);                                       \
			MAKEARGS_ASSERT(MAKEARGS_EXIT_USAGE, argc > i + 1,                      \
											"%s: missing argument for %s", __func__, argv[i]);      \
			i++;                                                                    \
			list[list##_count] = argv[i];                                           \
			list##_count++;                                                         \
		}

		MAKEARGS_FLAGS
		MAKEARGS_CUSTOM_FLAGS
		else if (argv[i][0] == '-')
		{
			MAKEARGS_PRINT(
					MAKEARGS_STDERR,
					MAKEARGS_COLOR_STR(MAKEARGS_TERM_YELLOW, "%s: Unknown flag %s\n"),
					__func__, argv[i]);
			MAKEARGS_DEFAULT_TARGET(argv[0]);
			MAKEARGS_EXIT(MAKEARGS_EXIT_USAGE);
		}
#	undef MAKEARGS_FLAG_FUNC
#	undef MAKEARGS_FLAG_BOOL
#	undef MAKEARGS_FLAG_LIST
#	undef MAKEARGS_FLAG_SET
		i++;
	}

	return i;
}

MAKEARGS_DEF size_t makeargs_set_vars(const size_t argc, const char** argv)
{
	size_t i = 1;

	while (i < argc)
	{
		if (MAKEARGS_STRCMP(argv[i], MAKEARGS_SEPARATOR) == 0)
		{
			return i + 1;
		}
		else if (argv[i][0] == '-')
		{
			makeargs__skip_if_list_flag(argv, &i);
			i++;
			continue;
		}
		else
		{
			makeargs_set_from_var(argv[i]);
			i++;
		}
	}

	return i;
}

MAKEARGS_DEF size_t makeargs_run_targets(const size_t argc, const char** argv)
{
	if (argc == 1)
	{
		MAKEARGS_DEFAULT_TARGET(argv[0]);
		return 1;
	}

	for (size_t j = 0; j < makeargs__targets_count; ++j)
	{
		makeargs__targets[j].visit.state = MAKEARGS__UNVISITED;
	}

	size_t i = 1;

	while (i < argc)
	{
		char* eq_pos = MAKEARGS_STRCHR(argv[i], '=');

		if (MAKEARGS_STRCMP(argv[i], MAKEARGS_SEPARATOR) == 0)
		{
			return i + 1;
		}
		else if (eq_pos != NULL || argv[i][0] == '-')
		{
			makeargs__skip_if_list_flag(argv, &i);
			i++;
			continue;
		}

		bool found = false;

		for (size_t j = 0; j < makeargs__targets_count; ++j)
		{
			makeargs__target_t* t = &makeargs__targets[j];

			if (MAKEARGS_STRCMP(argv[i], t->name) != 0)
			{
				continue;
			}

			found = true;

			makeargs__build_deps(t->deps_count, t->deps);

			if (t->output[0] == '\0' ||
					makeargs__build_out(t->output, t->deps_count, t->deps))
			{
				MAKEARGS_TARGET_CALL(t)
			}

			t->visit.state = MAKEARGS__VISITED;
			break;
		}

		if (!found)
		{
			MAKEARGS_PRINT(
					MAKEARGS_STDERR,
					MAKEARGS_COLOR_STR(MAKEARGS_TERM_YELLOW, "%s: Unknown target %s()\n"),
					__func__, argv[i]);
			MAKEARGS_DEFAULT_TARGET(argv[0]);
			MAKEARGS_EXIT(MAKEARGS_EXIT_USAGE);
		}

		i++;
	}

	return i;
}
#endif	// MAKEARGS_IMPLEMENTATION
// Licensed under the LGPL3 or later versions of the LGPL license.
// See the LICENSE file in the project root for more information.
