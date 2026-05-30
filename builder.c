#include <limits.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <unistd.h>
#include <stdarg.h>
#include <time.h>

#define free(x) free((void *) &(x)[0])

#if _WIN32
#define popen(cmd, mode) _popen(cmd, mode)
#error "TODO: define compiler"
#else
#define CCOMPILER "clang -std=c23"
#define CXXCOMPILER "clang++ -std=c++26 -Wno-c23-extensions -Wno-c99-designator"
#endif


static char * find_files(char const * path);
char * get_c_files(char const * files);
char * get_cpp_files(char const * files);
static int parent_dir(char const * file);


enum BuildTarget
{
	BT_WASM,
	BT_NATIVE, BuildTarget_LAST = BT_NATIVE
};
static struct {
	char const * name;
	char const * desc;
} target_names[BuildTarget_LAST+1] = {
	[BT_WASM] = { "wasm", "webassembly for the browser" },
	[BT_NATIVE] = { "native", "native application" }
};

enum AppMode
{
	AM_HEADLESS,
	AM_OPENGL, AppMode_LAST = AM_OPENGL
};
static struct {
	char const * name;
	char const * desc;
} mode_names[AppMode_LAST+1] = {
	[AM_HEADLESS] = {"headless", "a barebones application"},
	[AM_OPENGL] = {"opengl", "an OpenGL application"}
};

static void compile_runtime_module_to_obj(
	enum BuildTarget target,
	enum AppMode mode,
	char const * self_exe_actual,
	char const * module_name,
	char * obj_files,
	unsigned * obj_files_len);
static char const * compile_project_to_obj(
	enum BuildTarget target,
	enum AppMode mode,
	char const * self_exe_actual,
	char const * project_path,
	char * obj_files,
	unsigned * obj_files_len,
	unsigned depc,
	char const * const* depv,
	char const * const * depnv,
	char const * project_inherit_deps_path);
static void link_obj_files(enum BuildTarget target, char const * obj_files, char const * project_path, char const * proj_name);
static void package_executable(
	enum BuildTarget target,
	enum AppMode mode,
	char const * self_exe_actual,
	char const * src_dir,
	char const * proj_name);

char const * rmbrt_library_folder = NULL;

static unsigned long long now_ms()
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (unsigned long long)ts.tv_sec * 1000 + (ts.tv_nsec / 1000000);
}

int main(int argc, char * argv[], char * envv[])
{
	if(argc < 4)
	{
print_usage:
		FILE * o = stderr;
		fprintf(o, "usage: %s <mode> <target> <src folder>#<proj name> <dep#name...>\n", argv[0]);
		fputs("\t<mode>: what kind of application you want.\n", o);
		for(unsigned i = 0; i <= AppMode_LAST; i++)
			fprintf(o, "\t\t\"%s\" - %s.\n", mode_names[i].name, mode_names[i].desc);
		fputs("\t<target>: the target platform to build for.\n", o);
		for(unsigned i = 0; i <= BuildTarget_LAST; i++)
			fprintf(o, "\t\t\"%s\" - %s\n", target_names[i].name, target_names[i].desc);
		fputs("\t<src folder>: .c and .cpp files location.\n", o);
		fputs("\t#<proj name>: the name of the project. This is optional.\n", o);
		fputs("\t<dep#name...>: additional folders of source files to include.\n"
			"\t\tAccessible via #include <name/...>. #name is optional.\n"
			"\t\tUse :dep to look for the dependency in $RMBRT_LIBRARY.\n"
			"\t\tOtherwise, it treats dep as a relative path.\n", o);
		exit(1);
	}
	char const * mode_arg = argv[1];
	char const * target_arg = argv[2];
	char * src = argv[3];
	char * proj_name = src;

	int depc = argc - 4;
	char ** depv = argv+4;
	char ** depnv = (char **)malloc(sizeof(char *) * depc);

	enum BuildTarget target;
	enum AppMode mode;

	if(rmbrt_library_folder = getenv("RMBRT_LIBRARY"))
	{
		if(!*rmbrt_library_folder) rmbrt_library_folder = NULL;
		else
		{
			unsigned len = strlen(rmbrt_library_folder);
			if(rmbrt_library_folder[len-1] == '/')
			{
				char * fix = malloc(len);
				memcpy(fix, rmbrt_library_folder, len);
				fix[len-1] = 0;
				rmbrt_library_folder = fix;
			}
		}
	}


	// parse target.
	for(unsigned i = 0; i <= BuildTarget_LAST; i++)
		if(strcmp(target_names[i].name, target_arg) == 0)
		{
			target = (enum BuildTarget) i;
			goto found_target;
		}
	fprintf(stderr, "invalid <target>: %s\n", target_arg);
	goto print_usage;
found_target:

	// parse mode.
	for(unsigned i = 0; i <= AppMode_LAST; i++)
		if(strcmp(mode_names[i].name, mode_arg) == 0)
		{
			mode = (enum AppMode)i;
			goto found_mode;
		}
	fprintf(stderr, "invalid <mode>: %s\n", mode_arg);
	goto print_usage;
found_mode:


	// parse source/project.
	src = strtok(src, "#");
	int src_len = strlen(src);
	if(src[src_len-1] == '/')
		src[--src_len] = 0;
	if(!src_len)
	{
		fputs("invalid project path", stderr);
		exit(1);
	}

	proj_name = strtok(NULL, ":");
	if(!proj_name)
	{
		proj_name = src + parent_dir(src);
		proj_name += *proj_name == '/';
	}
	printf("Project \"%s\" (%s/)\n"
		"\t%s as %s\n",
		proj_name, src,
		mode_names[mode].desc,
		target_names[target].desc);

	char const * real_src = realpath(src, NULL);

	// fix up dependency names
	for(int i = 0; i < depc; i++)
	{
		char * dep = depv[i];
		dep = strtok(dep, "#");
		if(*dep == ':')
		{
			dep++;

			if(!rmbrt_library_folder)
			{
				fprintf(stderr, "requested dependency :%s, but $RMBRT_LIBRARY is not configured!\n", dep);
				exit(1);
			}

			char * buffer = malloc(2048);
			snprintf(buffer, 2048, "%s/%s", rmbrt_library_folder, dep);
			dep = depv[i] = buffer;
		}

		int dep_len = strlen(dep);
		depnv[i] = strtok(NULL, ":");
		if(dep[dep_len-1] == '/')
		{
			if(dep_len == 1)
			{
				fprintf(stderr, "invalid dependency path %d: \"%s/\"\n", i, dep);
				exit(1);
			}
			dep[--dep_len] = 0;
		}
		if(!depnv[i])
			for(int j = dep_len; j--;)
				if(dep[j] == '/')
				{
					depnv[i] = &dep[j];
					break;
				}
	}


/* RmbRT build system & runtime.

	Multi-target general build system for C/C++ applications, targeting native linux and web, as well as supporting multimedia applications. This will later be extended to also handle C/C++/RL projects, and will become the foundation of the RL build system and RL OS. It can later be extended to handle more platforms (windows, mobile, etc.).

	Writing a program with this build system & runtime will ensure it runs everywhere without requiring additional maintenance or per-application porting. The runtime is detached from the application source code, so applications can be distributed easily.

	Additions to the program model: the application does not own the main() function. This is because browsers cannot have blocking execution. Or, we have to insist on webassembly promise support.

	mode/ - injects headers and libraries based on which app mode is chosen.
		common/ - ? heap etc.?
		opengl/ - opengl functions get exposed here.
		terminal/ - terminal functionality
		headless/ - no additional functionality is exposed. Useful for libraries.
			Including a library makes it headless by default, or inherit the main application's mode. If the main application does not use the required mode for the library, it will fail to compile. So if we have an OpenGL application, and we include a terminal project as library, it fails.

	target/ - the platform files.
		common/ - heap, other syscalls? Or is this mode/common?
		wasm/

	app/
		*.c - c source files
		*.cpp - cpp source files
		*.rl (later on) - RL source files
		*.js - extra js bindings for the web target
		*.html - a custom html file's <body>?
		TODO: how to load multiple WASM files? We want to be able to separate out a runtime WASM from from the application WASM, so that it can get cached (such as an engine maybe?). This would allow us to cache modules in the browser, and patch them independently of each other (such as patching the engine vs. patching the game, or something).
			For starters, we could do something like:
				./build opengl wasm game engine
			where "game" is selected as the main executable and can supply a custom .html, while "engine" is the engine and if it supplies a .html, that gets overridden by the main executable. The engine sources simply get included in the main executable's compilation. We can make a more sophisticated setup later on, involving caching or something. And this would also work nicely for native:
				./build opengl native game engine
			where it builds a native application, with "engine" as a static or dynamic library. Maybe we can specify this in the dependency.

			The generated HTML file can also already include file hashes to make optimal use of caches.

	Use app:debug or app:release to specify flags? Or should it be on the platform. Maybe we can specify opengl:debug wasm:debug app:debug dependency:debug:
		opengl:debug debugs the opengl interface.
		wasm:debug debugs the wasm runtime.
		app:debug debugs the app.
		dependency:debug debugs the dependency.
	This way, we can control exactly what part we want to debug and what not to:
		opengl:release wasm:release app:debug
	for example.

	We can also have per-target flags, such as:
		wasm:release,heap-debug
	to debug the heap.

	Or:
		opengl,basic
	to not opt into any advanced functionality.

	For now, we do not add flags to apps / dependencies, as they would need custom handling logic for the app, which means we would need an additional builder executable for each app, and then that would have to somehow interact with our main builder.

	Another thing to consider is that maybe we want a terminal app with sound, or one without sound, or a headless audio app, so we might have multiple app modes, some of which are mutually exclusive, like opengl and terminal.


	Program structure:

	launcher - the main native executable, or for web, the web page.
		main program - can be linked into the launcher?
		core runtime - loaded dynamically, takes care of input preferences, user profile, etc.
		extension/mode - loaded dynamically, can be patched separately

	On the web, the launcher can automatically load the latest core runtime and extension versions, without the game requiring a rebuild. The launcher can take care of user preferences, keyboard layout, input method configurations (for controllers for example), etc. The launcher can also function like the steam overlay, and be an in-game control center that allows for example to explicitly load an older runtime, etc. If we add an account system, the launcher could also store profile preferences on a server to allow for device-independent settings (in addition to per-device settings).

	For native, the same server-side profile could be used for preferences, and older runtime versions could be chosen in case of broken updates, or there could be specific runtime distributions that are optimised for a specific target, in addition to generic runtimes (such as having a vulkan and an opengl graphics module).

	A steam-overlay-like dashboard could also help with permission management.
*/
	char *self_exe_actual;
	ssize_t self_exe_actual_len;
	{
		char out_file[PATH_MAX];
		if((self_exe_actual_len = readlink("/proc/self/exe", out_file, sizeof(out_file))) == -1)
		{
			perror("readlink");
			return 1;
		}
		out_file[self_exe_actual_len] = '\0';
		if(!(self_exe_actual = realpath(out_file, NULL)))
		{
			perror("realpath");
			return 1;
		}
	}


	// accumulates the .o files for the entire compilation. For now, these are all stored in /tmp/.
	// later on, we might want to have caching in there, too, although caching C is a huge pain, because of header includes that would have to be considered. I think it makes most sense to 
	char * obj_files = malloc(16 * 1024 * 1024);
	unsigned obj_files_len = 0;


	unsigned long long start_mods = now_ms();
	// runtime/common.
	compile_runtime_module_to_obj(target, AM_HEADLESS, self_exe_actual, "common",
		obj_files, &obj_files_len);

	// target/ - basic target-specific runtime environment stuff.
	compile_runtime_module_to_obj(target, AM_HEADLESS, self_exe_actual, target_names[target].name,
		obj_files, &obj_files_len);

	// runtime/mode.
	if(mode != AM_HEADLESS)
		compile_runtime_module_to_obj(target, mode, self_exe_actual, mode_names[mode].name,
			obj_files, &obj_files_len);
	unsigned long long end_mods = now_ms();

	char const * src_files = find_files(src);

	unsigned long long start_proj = now_ms();
	// main project.
	char const * main_deps = compile_project_to_obj(target, mode, self_exe_actual, src, obj_files, &obj_files_len, depc, (char const * const *)depv, (char const * const *)depnv, NULL);
	unsigned long long end_proj = now_ms();

	unsigned long long start_deps = now_ms();
	// compile dependencies
	for(int i = 0; i < depc; i++)
		compile_project_to_obj(target, mode, self_exe_actual, depv[i], obj_files, &obj_files_len, 0, NULL, NULL, main_deps);
	unsigned long long end_deps = now_ms();

	unsigned long long start_link = now_ms();
	// assemble the final project.
	link_obj_files(target, obj_files, src, proj_name);
	unsigned long long end_link = now_ms();

	unsigned long long start_package = now_ms();
	package_executable(target, mode, self_exe_actual, src, proj_name);
	unsigned long long end_package = now_ms();

	printf("  Mods: %.3fs, proj: %.3fs, deps: %.3fs, link: %.3fs, package: %.3fs\n",
		(end_mods - start_mods) / 1000.f,
		(end_proj - start_proj) / 1000.f,
		(end_deps - start_deps) / 1000.f,
		(end_link - start_link) / 1000.f,
		(end_package - start_package) / 1000.f);

	return 0;
}






// concatenated strings of all file names, separated by \0. Empty string marks end.
static char * find_files(char const * path)
{
	enum { BUFFER_SIZE = 16 * 1024 * 1024 };
	char * output = (char *)malloc(BUFFER_SIZE);
	FILE * process = NULL;

	{ // find files.
#if _WIN32
#error "TODO: find files on windows"
#else
		char cmd[1024];
		if(snprintf(cmd, sizeof(cmd), "find %s -type f", path) >= sizeof(cmd))
		{
			fputs("Path too long\n", stderr);
			exit(1);
		}

		process = popen(cmd, "r");
#endif
	}

	if(!process)
	{
		fputs("Failed to find files", stderr);
		exit(1);
	}

	unsigned read = fread(output, 1, BUFFER_SIZE-1, process);
	if(!feof(process))
	{
		fputs("Too many files", stderr);
		exit(1);
	}
	if(pclose(process) != 0)
	{
		exit(1);
	}

	for(unsigned i = 0; i < read; i++)
		if(output[i] == '\n')
			output[i] = '\0';
	output[read] = '\0';
	output[read+1] = '\0';

	return output;
}


static int parent_dir(char const * file)
{
	assert(file != NULL);

	int len = strlen(file);
	while(len >= 0 && file[len] != '/')
		--len;

	return len;
}


#define CLANG_WASM_ARGS "--target=wasm32 -msimd128 -mrelaxed-simd -mbulk-memory -nostdlib -flto -ffreestanding -ffunction-sections -fdata-sections -fvisibility=hidden -Wall -Wextra -Wno-unused-function -Werror -Wfatal-errors -include rmbrt-runtime.h -O2"

static void compile_c_to_obj(
	enum BuildTarget target,
	enum AppMode mode,
	char const * src_dir,
	char const * out_dir,
	char const * src_file_rel,
	char const * self_exe_actual,
	char const * dep_folder,
	char const * project_inherit_deps_path)
{
	enum { CMD_SIZE = 16 * 1024 * 1024 };
	char * cmd = (char *)malloc(CMD_SIZE);

	snprintf(cmd, CMD_SIZE,
		"mkdir -p %s/%.*s", out_dir, parent_dir(src_file_rel), src_file_rel);
	if(system(cmd) != 0)
	{
		printf("src_dir: %s\nout_dir: %s\n, src_file_rel: %s\n, self_exe_actual: %s\ncmd: %s\n", src_dir, out_dir, src_file_rel, self_exe_actual, cmd);
		fprintf(stderr, "[C   ] Failed to create directory %s/%.*s\n", out_dir, parent_dir(src_file_rel), src_file_rel);
		exit(1);
	}

	switch(target)
	{
	case BT_WASM:
		snprintf(cmd, CMD_SIZE,
			CCOMPILER
			" " CLANG_WASM_ARGS
			" -I %.*s/common"
			" -I%.*s/%s"
			" -I%.*s/%s"
			" %s%s"
			" %s%s"
			" -c %s/%s.c"
			" -o %s/%s.o",
			parent_dir(self_exe_actual), self_exe_actual,
			parent_dir(self_exe_actual), self_exe_actual, target_names[target].name,
			parent_dir(self_exe_actual), self_exe_actual, mode_names[mode].name,
			dep_folder ? "-I" : "", dep_folder ? dep_folder : "",
			project_inherit_deps_path ? "-I" : "", project_inherit_deps_path ? project_inherit_deps_path : "",
			src_dir,
			src_file_rel,
			out_dir, src_file_rel);
		break;
	default: fputs("Build target not yet implemented for C\n", stderr); exit(1);
	}

	int status = system(cmd);
	free(cmd);
	if(status != 0)
	{
		fprintf(stderr, "\t[C   ] Failed to compile %s\n", src_file_rel);
		exit(1);
	}

	fprintf(stdout, "\t[C   ] Compiled %s.c\n", src_file_rel);
}



static void compile_cpp_to_obj(
	enum BuildTarget target,
	enum AppMode mode,
	char const * src_dir,
	char const * out_dir,
	char const * src_file_rel,
	char const * self_exe_actual,
	char const * dep_folder,
	char const * project_inherit_deps_path)
{
	enum { CMD_SIZE = 16 * 1024 * 1024 };
	char * cmd = (char *)malloc(CMD_SIZE);

	snprintf(cmd, CMD_SIZE,
		"mkdir -p %s/%.*s", out_dir, parent_dir(src_file_rel), src_file_rel);
	if(system(cmd) != 0)
	{
		fprintf(stderr, "\t[C++ ] Failed to create directory %s/%.*s\n", out_dir, parent_dir(src_file_rel), src_file_rel);
		exit(1);
	}

	switch(target)
	{
	case BT_WASM:
		snprintf(cmd, CMD_SIZE,
			CXXCOMPILER
			" " CLANG_WASM_ARGS
			" -I %.*s/common"
			" -I%.*s/%s"
			" -I%.*s/%s"
			" %s%s"
			" %s%s"
			" -c %s/%s.cpp"
			" -o %s/%s.o",
			parent_dir(self_exe_actual), self_exe_actual,
			parent_dir(self_exe_actual), self_exe_actual, target_names[target].name,
			parent_dir(self_exe_actual), self_exe_actual, mode_names[mode].name,
			dep_folder ? "-I" : "", dep_folder ? dep_folder : "",
			project_inherit_deps_path ? "-I" : "", project_inherit_deps_path ? project_inherit_deps_path : "",
			src_dir,
			src_file_rel,
			out_dir, src_file_rel);
		break;
	default: fputs("Build target not yet implemented for C++\n", stderr); exit(1);
	}

	int status = system(cmd);
	free(cmd);
	if(status != 0)
	{
		fprintf(stderr, "\t[C++ ] Failed to compile %s.cpp\n", src_file_rel);
		exit(1);
	}

	fprintf(stdout, "\t[C++ ] Compiled %s.cpp\n", src_file_rel);
}

// From a list of strings, filters out all strings that end with "extension", and strips away the extension and base directory. The base directory must always be part of the strings.
char * filter_files(char const * src_files, char const * extension, int strip_base_dir)
{
	char * files = malloc(16 * 1024 * 1024);
	char * write = files;

	int extension_len = strlen(extension);

	for(int file_len; (file_len = strlen(src_files)) != 0; src_files += file_len + 1)
	{
		if(!(file_len > strip_base_dir))
		{
			printf(
				"\textension: %s\n"
				"\tfile: %s\n"
				"\tfile_len: %d\n"
				"\tstrip_base_dir: %d\n",
				extension, src_files, file_len, strip_base_dir);
		}
		assert(file_len > strip_base_dir);

		if(strcmp(src_files+(file_len-extension_len), extension) != 0)
		{
#if DEBUG
			printf("[SKIP] %s\n", src_files);
#endif
			continue;
		}

		char const * start = write;
		for(int i = 0; i < file_len - strip_base_dir - extension_len; i++)
			*write++ = src_files[i+strip_base_dir];
		*write++ = '\0';
#if DEBUG
		printf("[%s] %s (%s)\n", extension, src_files, start);
#endif
	}
	*write = 0;

#if DEBUG
	puts("END_FIND");
#endif

	return files;
}

// Compiles the folder runtime/<module_name> into object files.
static void compile_runtime_module_to_obj(
	enum BuildTarget target, // build target platform.
	enum AppMode mode,
	char const * self_exe_actual, // location of the builder exe.
	char const * module_name, // which subfolder of runtime/ to compile.
	char * obj_files, // start of the list of .o files.
	unsigned * obj_files_len) // current length of the .o file list.
{
	printf("[MOD ] %s (%s)\n", module_name, target_names[target].name);

	char src[PATH_MAX];
	int src_len = snprintf(src, sizeof(src), "%.*s/%s",
		parent_dir(self_exe_actual), self_exe_actual, module_name);

	char const * src_files = find_files(src);
	char const * src_c_files = filter_files(src_files, ".c", src_len+1);
	char const * src_cpp_files = filter_files(src_files, ".cpp", src_len+1);
	free(src_files);

	// for example: /tmp/.rmbrt-runtime/wasm/common/*.o
	char out[PATH_MAX];
	int out_len = snprintf(out, sizeof(out),
		"/tmp/.rmbrt-runtime/%s/%s",
		target_names[target].name,
		module_name);

	char out_o[PATH_MAX+2];
	snprintf(out_o, sizeof(out_o), "%s.o", out);

	FILE * f;
	if((f = fopen(out_o, "rw")))
	{
		do *obj_files_len += fread(&obj_files[*obj_files_len], 1, 1024 * 1024, f);
		while(!feof(f));

		fclose(f);
		return;
	}

	char const * obj_files_start = &obj_files[*obj_files_len];

	for(char const * c_file = src_c_files; *c_file; c_file++)
	{
		char const * c_file_rel = c_file;
		compile_c_to_obj(
			target,
			mode,
			src,
			out,
			c_file_rel,
			self_exe_actual,
			NULL,
			NULL);

		*obj_files_len += sprintf(
			&obj_files[*obj_files_len],
			"%s/%s.o ",
			out,
			c_file_rel);

		c_file += strlen(c_file);
	}

	for(char const * cpp_file = src_cpp_files; *cpp_file; cpp_file++)
	{
		char const * cpp_file_rel = cpp_file;
		compile_cpp_to_obj(
			target,
			mode,
			src,
			out,
			cpp_file_rel,
			src, // include path
			NULL,
			NULL);
		*obj_files_len += sprintf(
			&obj_files[*obj_files_len],
			"%s/%s.o ",
			out,
			cpp_file_rel);
		cpp_file += strlen(cpp_file);
	}

	free(src_c_files);
	free(src_cpp_files);

	f = fopen(out_o, "w");
	fwrite(obj_files_start, 1, &obj_files[*obj_files_len] - obj_files_start, f);
	fclose(f);
}

// Compiles the folder <project_path> into object files.
// Returns dependency folder.
static char const * compile_project_to_obj(
	enum BuildTarget target, // build target platform.
	enum AppMode mode,
	char const * self_exe_actual, // location of the builder exe.
	char const * project_path, // main folder of the project sources.
	char * obj_files, // start of the list of .o files.
	unsigned * obj_files_len, // current length of the .o file list.
	unsigned depc, // dependencies (for include)
	char const * const * depv,
	char const * const * depnv, // whether dependencies need to be created (only for main project)
	char const * project_inherit_deps_path) // dep folder to reuse.
{
	char const * src = realpath(project_path, NULL);
	int src_len = strlen(src);

	srand(time(NULL));
	char * dep_folder = malloc(256);
	snprintf(dep_folder, 256,
		"/tmp/.rmbrt-runtime/dep-folder/%p%d", src, rand());

	int is_dep = project_inherit_deps_path != NULL;
	char const * name = is_dep ? "DEP " : "PROJ";

	if(depc)
	{
		char * buffer = (char *)malloc(4096);
		snprintf(buffer, 4096,
			"mkdir -p %s", dep_folder);
		if((system(buffer) != 0))
		{
			fprintf(stderr, "[%s] Failed to create dependency link folder\n", name);
			exit(1);
		}

		for(int i = 0; i < depc; i++)
		{
			char const * dep_real = realpath(depv[i], NULL);
			if(!dep_real)
			{
				fprintf(stderr, "[%s] unresolvable dependency path %s (%s)\n", name, depv[i], depnv[i]);
				exit(1);
			}
			snprintf(buffer, 4096,
				"ln -s %s %s/%s",
				dep_real, dep_folder, depnv[i]);
			free(dep_real);

			if((system(buffer) != 0))
			{
				fprintf(stderr, "[%s] unable to create dependency alias for %s (%s)\n", name, depv[i], depnv[i]);
				exit(1);
			}
		}
	}

	printf("[%s] %s/ (%s %s)\n", name, project_path, mode_names[mode].name, target_names[target].name);

	char * src_files = find_files(src);
	char const * src_c_files = filter_files(src_files, ".c", src_len+(src[src_len-1] != '/'));
	char const * src_cpp_files = filter_files(src_files, ".cpp", src_len+(src[src_len-1] != '/'));
	free(src_files);

	// for example: /tmp/.rmbrt-runtime/wasm/common/*.o
	char out[PATH_MAX];
	int out_len = snprintf(out, sizeof(out),
		"/tmp/.rmbrt-runtime/%s/proj/%s",
		target_names[target].name,
		src + (src[0] == '/'));

	char out_o[PATH_MAX+2];
	snprintf(out_o, sizeof(out_o), "%s.o", &out[0]);

	FILE * f;
	if(0 && is_dep)
		if((f = fopen(out_o, "rw")))
		{
			do *obj_files_len += fread(&obj_files[*obj_files_len], 1, 1024 * 1024, f);
			while(!feof(f));

			fclose(f);
			return dep_folder;
		}
	char const * obj_files_start = &obj_files[*obj_files_len];


	for(char const * c_file = src_c_files; *c_file; c_file++)
	{
		char const * c_file_rel = c_file;
		compile_c_to_obj(
			target,
			mode,
			src,
			out,
			c_file_rel,
			self_exe_actual,
			dep_folder,
			project_inherit_deps_path
		);

		*obj_files_len += sprintf(
			&obj_files[*obj_files_len],
			"%s/%s.o ",
			out,
			c_file_rel);

		c_file += strlen(c_file);
	}

	for(char const * cpp_file = src_cpp_files; *cpp_file; cpp_file++)
	{
		char const * cpp_file_rel = cpp_file;
		compile_cpp_to_obj(
			target,
			mode,
			src,
			out,
			cpp_file_rel,
			self_exe_actual,
			dep_folder,
			project_inherit_deps_path
		);
		*obj_files_len += sprintf(
			&obj_files[*obj_files_len],
			"%s/%s.o ",
			out,
			cpp_file_rel);
		cpp_file += strlen(cpp_file);
	}

	free(src);
	free(src_c_files);
	free(src_cpp_files);

	if(is_dep)
	{
		f = fopen(out_o, "w");
		fwrite(obj_files_start, 1, &obj_files[*obj_files_len] - obj_files_start, f);
		fclose(f);
	}

	return dep_folder;
}

#define WASM_LINKER "wasm-ld --allow-undefined --lto-O2 -O2 --gc-sections --no-entry --export-dynamic" " -s"


static void link_obj_files(
	enum BuildTarget target,
	char const * obj_files,
	char const * src_dir,
	char const * proj_name)
{
	enum { CMD_SIZE = 16 * 1024 * 1024 };
	char * cmd = (char *)malloc(CMD_SIZE);

	char const * src = realpath(src_dir, NULL);
	int src_len = strlen(src);


	char out_file[PATH_MAX];

	switch(target)
	{
	case BT_WASM:
		sprintf(out_file, "/tmp/.rmbrt-runtime/%s/proj/%s/%s.wasm",
			target_names[target].name, src, proj_name);

		sprintf(cmd,
			WASM_LINKER
			" %s"
			" -o \"%s\"",
			obj_files,
			out_file);
		break;
	default:
		fputs("Linking not yet supported for selected build target\n", stderr);
		exit(1);
	}

	if((system(cmd) != 0))
	{
		fprintf(stderr, "[LINK] Failed to link %s\n", proj_name);
		exit(1);
	}

	printf("[LINK] Linked %s\n", proj_name);

	free(src);
	free(cmd);
}

static void fpipef(FILE * out, char const * format, ...)
{
	va_list ap;
	va_start(ap, format);

	char path[PATH_MAX];
	vsprintf(path, format, ap);

	FILE * in = fopen(path, "r");
	if(!in)
	{
		fprintf(stderr, "unable to open file for piping: %s\n", path);
		exit(1);
	}

	char buffer[4096];
	while(!feof(in))
	{
		unsigned count = fread(buffer, 1, sizeof(buffer), in);
		fwrite(buffer, 1, count, out);
	}
	fclose(in);
}

static void fhexpipef(FILE * out, char const * format, ...)
{
	va_list ap;
	va_start(ap, format);

	char path[PATH_MAX];
	vsprintf(path, format, ap);

	FILE * in = fopen(path, "r");
	if(!in)
	{
		fprintf(stderr, "unable to open file for piping: %s\n", path);
		exit(1);
	}

	char buffer[4096*2];

	static char const hex[16] = "0123456789abcdef";
	while(!feof(in))
	{
		unsigned count = fread(buffer, 1, sizeof(buffer)/2, in);
		for(unsigned i = count; i-->0;)
		{
			unsigned char byte = buffer[i];
			buffer[2*i] = hex[byte >> 4];
			buffer[2*i+1] = hex[byte & 0xf];
		}

		fwrite(buffer, 2, count, out);
	}
	fclose(in);
}

static char const b64_table[64] =
	"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

static inline void encode_b64_triplet(
	char * write,
	unsigned char v0, unsigned char v1, unsigned char v2)
{
	// Base64 uses big-endian so the bit order is all messed up.

	// 2-7.
	write[0] = b64_table[v0 >> 2];
	// 0-1, 4-7.
	write[1] = b64_table[((v0 & 3) << 4) | (v1>>4)];
	// 0-3, 6-7.
	write[2] = b64_table[((v1 & 15) << 2) | (v2>>6)];
	// 0-5.
	write[3] = b64_table[v2 & 63];
}

static void fb64pipef(FILE * out, char const * format, ...)
{
	va_list ap;
	va_start(ap, format);

	char path[PATH_MAX];
	vsprintf(path, format, ap);

	FILE * in = fopen(path, "r");
	if(!in)
	{
		fprintf(stderr, "unable to open file for piping: %s\n", path);
		exit(1);
	}

	enum { BUFFER_SIZE = 1024 };
	char read[3 * BUFFER_SIZE];
	char dst[4 * BUFFER_SIZE];


	unsigned overhang = 0;
	while(!feof(in))
	{
		unsigned count = fread(read+overhang, 1, BUFFER_SIZE, in);
		unsigned triplets = (count + overhang) / 3;
		overhang = (count + overhang) % 3;

		for(unsigned i = 0; i<triplets; i++)
			encode_b64_triplet(&dst[4*i], read[3*i], read[3*i+1], read[3*i+2]);
		fwrite(dst, 4, triplets, out);

		// copy overhang over to the next iteration.
		for(unsigned i = 0; i < overhang; i++)
			read[i] = read[triplets * 3 + i];
	}

	// final iteration, if needed.
	if(overhang)
	{
		read[overhang] = 0;
		read[overhang+1] = 0;
		encode_b64_triplet(dst, read[0], read[1], read[2]);
		dst[1+overhang] = '=';
		dst[2+overhang] = '=';
		fwrite(dst, 4, 1, out);
	}

	fclose(in);
}

static void package_executable(
	enum BuildTarget target,
	enum AppMode mode,
	char const * self_exe_actual,
	char const * src_dir,
	char const * proj_name)
{
	switch(target)
	{
	case BT_NATIVE: return;
	case BT_WASM:
	{
		char const * src_abs = realpath(src_dir, NULL);
		char html_file[PATH_MAX];
		sprintf(html_file, "/tmp/.rmbrt-runtime/wasm/proj/%s/%s.html",
			src_abs, proj_name);


		FILE * html = fopen(html_file, "w");

		char inc[PATH_MAX];
		fputs(
"<!DOCTYPE html>\n"
"<html>\n"
"<head>\n"
"	<meta charset=\"utf-8\">\n"
"	<style> body { margin: 0; padding: 0; }</style>\n"
"	<title>", html);
		for(char const * name = proj_name; *name; ++name)
			if(*name != '<' && *name != '&')
				fputc(*name, html);
			else if(*name == '<')
				fputs("&lt;", html);
			else if(*name == '&')
				fputs("&amp;", html);
		fputs("</title>\n"
"	<script>\n"
"		var createWasmApp;\n"
"		var wasmApp = new Promise((accept) => { createWasmApp = accept; });\n"
"		wasmApp.then(app => app.on_start());\n"
"		const wasm_b64_string = \"", html);
		fb64pipef(html, "/tmp/.rmbrt-runtime/wasm/proj/%s/%s.wasm", src_abs, proj_name);
		fputs("\";\n", html);
		fpipef(html, "%.*s/wasm/wasm.js",
			parent_dir(self_exe_actual), self_exe_actual);
		fputs("\nwindow.bindings={syscalls:{}, extensions:{}};\n", html);
		fpipef(html, "%.*s/wasm/env/input.js",
			parent_dir(self_exe_actual), self_exe_actual);
		fpipef(html, "%.*s/wasm/env/fs.js",
			parent_dir(self_exe_actual), self_exe_actual);
		fputs("\n"
"	</script>\n"
"</head>\n"
"<body>\n", html);
		switch(mode)
		{
		case AM_OPENGL:
		{
			fputs("\t<script>\n", html);
			fpipef(html, "%.*s/opengl/wasm/bindings.js",
				parent_dir(self_exe_actual), self_exe_actual);
			fputs("\n\t</script>\n", html);

			fpipef(html, "%.*s/opengl/wasm/body-contents.html",
				parent_dir(self_exe_actual), self_exe_actual);
		} break;
		}
		fputs("\n\t<script>\n\t\t createWasmApp(new Wasm(Uint8Array.fromBase64(wasm_b64_string), bindings));\n\t</script>\n", html);
		fputs(
"</body>\n"
"</html>\n", html);

		printf(
			"[PACK] Packaged web app\n"
			"  at <file://%s>.\n",
			html_file);
		free(src_abs);
		fclose(html);
	} break;
	default:
		fputs("Packaging not supported for selected build target", stderr);
		exit(1);
	}
}