# RmbRT runtime / build system

Crossplatform code runtime and build system.

## Usage

```
./build <mode> <target> <src folder>#<proj name> <dep#name...>
	<mode>: what kind of application you want.
		"headless" - a barebones application.
		"opengl" - an OpenGL application.
	<target>: the target platform to build for.
		"wasm" - webassembly for the browser
		"native" - native application
	<src folder>: .c and .cpp files location.
	#<proj name>: the name of the project. This is optional.
	<dep#name...>: additional folders of source files to include.
		Accessible via #include <name/...>. #name is optional.
```

Currently only supports C/C++ code and only wasm as a target.
The builder executable only supports linux so far.
Will be extended in the future.

You can use this either by including a full copy of the runtime in a project as a submodule, or with a global install.
The builder executable automatically selects source files from the location of the executable, regardless of the current working directory, so you can simply use a symlink / `$PATH` entry to invoke it.