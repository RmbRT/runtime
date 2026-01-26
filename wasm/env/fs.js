(() => {

const OS_fs = {
	WriteFile(name, name_len, start, size)
	{
		let data = this.memory_span(start, size);
		let name_str = this.str(name, name_len);
		let file = URL.createObjectURL(new File([data], name_str));

		let link = document.createElement("A");
		link.download = name_str;
		link.href = file;
		link.style.display = "none";
		document.body.appendChild(link);
		link.click();

		window.setTimeout(function() {
			URL.revokeObjectURL(file);
			document.body.removeChild(link);
		}, 1);

		return 0;
	},

	RequestFile(description, description_len, mime, mime_len)
	{
		let desc = this.str(description, description_len);
		let mim = this.str(mime, mime_len);

		if(!confirm("Program requests to load a file:\n    " + desc))
			return 5; // FORBIDDEN

		let input = document.createElement("INPUT");
		input.type = "file";
		input.style.display = "none";
		if(mime) input.accept = mime;

		let picked = false;
		let triggered = false;


		input.addEventListener("change", () => {
			if(input.files.length == 1)
				picked = true;

			let file = input.files[0];
			let data = null;
			(async() => { data = await file.bytes(); })();
			if(!data)
			{
				alert("Could not load data from disk synchronously!");
				throw new Error("Could not load data from disk synchronously!");
			}

			let buf = this.on_file_drop(alloc_fn, data.length, user_ptr)
			if(!buf)
				return 6; // MEMORY

			this.memory_span(buf, data.length).set(data);
		});


		document.body.appendChild(input);
		input.click();
		document.body.removeChild(input);

		return 0; // OK
	}
};

for(let fn in OS_fs)
	bindings.syscalls["__wasm_OS_fs_" + fn] = OS_fs[fn];
})();