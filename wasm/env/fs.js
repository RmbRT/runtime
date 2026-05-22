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
		}, 60000);

		return 0;
	},

	RequestFile(description, description_len, mime, mime_len)
	{
		let desc = this.str(description, description_len);
		let mim = this.str(mime, mime_len);

		if(desc)
			if(!confirm("Program requests to load a file:\n    " + desc))
				return 5; // FORBIDDEN

		let input = document.createElement("INPUT");
		input.type = "file";
		input.style.display = "none";
		if(mim) input.accept = mim;

		let picked = false;
		let triggered = false;


		input.addEventListener("change", () => {
			if(input.files.length == 1)
				picked = true;

			let file = input.files[0];
			(async() => {
				let bytes = new Uint8Array(await file.arrayBuffer());
				if(!bytes)
				{
					alert("Could not load data from disk synchronously!");
					throw new Error("Could not load data from disk synchronously!");
				}

				let name_buf = this.on_file_drop_file_name.view;
				let name_bytes = new TextEncoder().encode(file.name);
				name_buf.set(name_bytes, 0);
				name_buf[name_bytes.length] = 0;
				let buf = this.on_file_drop(bytes.length)
				if(!buf)
					return 6; // MEMORY

				this.memory_span(buf, bytes.length).set(bytes);
				this.on_after_file_drop(buf, bytes.length);
			})();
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

// drag & drop support.
wasmApp.then(wasmApp => { if(wasmApp.on_file_drop) {
	document.body.addEventListener("dragover", (e) => { e.preventDefault(); });
	document.body.addEventListener("drop", (e) => {
		e.preventDefault();
		console.log("drop", {
			types: [...e.dataTransfer.types].map(f => f.toString()).join(),
			items: [...e.dataTransfer.items].map(f => f.kind + '.' + f.type).join(),
			files: [...e.dataTransfer.files].map(f => f.name).join()
		});

		for(let file of e.dataTransfer.files)
		{
			console.log("Reading ", file.name, file);
			(async() => {
				let bytes = new Uint8Array(await file.arrayBuffer());
				let name_buf = wasmApp.on_file_drop_file_name.view;
				let name_bytes = new TextEncoder().encode(file.name);
				if(name_bytes.length >= name_buf.length)
				{
					alert("File name too long!");
					throw new Error("File name too long!");
				}

				name_buf.set(name_bytes, 0);
				name_buf[name_bytes.length] = 0;
				let buf = wasmApp.on_file_drop(bytes.length);
				if(!buf)
					return console.log("rejected file");

				wasmApp.memory_span(buf, bytes.length).set(bytes);
				wasmApp.on_after_file_drop(buf, bytes.length);
			})();

		}
	});
}});