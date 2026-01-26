{const isBrowser = typeof global === "undefined";
const imports = isBrowser ? document.currentScript.imports : globalThis;
const exports = isBrowser ? (imports && !imports.ExportGlobally ? document.currentScript.exports ??= {} : globalThis) : (imports.ExportGlobally ? globalThis : module.exports ??= {});

exports.Wasm = class Wasm {
	#module;
	#memory;
	#instance;
	constructor(code, bindings) {
		this.#module = new WebAssembly.Module(code);

		this.raw = {};
		bindings ??= {};
		for(let v in bindings.extensions) if(bindings.extensions[v] instanceof Function)
			this[v] = bindings.extensions[v] = bindings.extensions[v].bind(this);
		for(let v in bindings.syscalls) if(bindings.syscalls[v] instanceof Function)
			bindings.syscalls[v] = bindings.syscalls[v].bind(this);

		this.#instance = new WebAssembly.Instance(this.#module, {env: bindings.syscalls});
		this.#memory = this.#instance.exports.memory;

		for(let i in this.#instance.exports)
			if(i.startsWith("_count_") || i in { "memory":0 })
				continue;
			else if(!i.startsWith("_get_"))
			{
				const e = this.#instance.exports[i];
				if(e instanceof Function)
				{ this.raw[i] = e; this[i] ??= e; continue; }
				console.warn(`skipping export ${i}`);
			}
			else
			{
				let mangled = i.replace("_get_", "");
				let [type, ...rest] = mangled.split("_");
				let name = rest.join("_");
				const isArray = type.endsWith("array");
				type = type.replace("array", "");

				let types = {
					"bool": [1, "Uint8"], "char": [1, "Uint8"],
					"i8": [1, "Int8"], "u8": [1, "Uint8"],
					"i16": [2, "Int16"], "u16": [2, "Uint16"],
					"i32": [4, "Int32"], "u32": [4, "Uint32"],
					"i64": [8, "BigInt64"], "u64": [8, "BigUint64"],
					"float": [4, "Float32"], "double": [8, "Float64"]
				};

				const memory = this.#instance.exports[i]();

				const mem = this.#memory;
				if(isArray)
				{
					const size =
						this.#instance.exports["_count_"+name]();
					const tsize = types[type]?.[0];
					if(!tsize) console.error(name, type);
					const bytes = size * tsize;

					const viewtmp = new DataView(mem.buffer, memory, bytes);
					const get = viewtmp["get"+types[type][1]];
					const set = viewtmp["set"+types[type][1]];

					this[name] = {
						get view() {
							return new Uint8Array(
								mem.buffer,
								memory,
								bytes);
						},
						get length() { return size; },
						get(i) {
							return get.call(
								new DataView(mem.buffer, memory, sz),
								i * tsize, true);
						},
						set(i, v) {
							return set.call(
								new DataView(mem.buffer, memory, sz),
								i * tsize, v, true);
						}
					};
				} else {
					const sz = types[type]?.[0];
					if(!sz) console.error(name, type);
					const viewtmp = new DataView(mem.buffer, memory, sz);
					const get = viewtmp["get"+types[type][1]];
					const set = viewtmp["set"+types[type][1]];
					Object.defineProperty(this, name, {
						get() { return get.call(new DataView(mem.buffer, memory, sz), 0, true) },
						set(v) { return set.call(new DataView(mem.buffer, memory, sz), 0, v, true); }
					});
				}
			}
	}

	get memory_f32() { return new Float32Array(this.#memory.buffer); }
	get memory_f32() { return new Int32Array(this.#memory.buffer); }
	get memory() { return new Uint8Array(this.#memory.buffer); }

	open_memory_view(start) { return new DataView(this.#memory.buffer, start, bytes); }
	memory_view(start, bytes) { return new DataView(this.#memory.buffer, start, bytes); }

	open_memory_span(start) {
		return new Uint8Array(this.#memory.buffer, start);
	}
	memory_span(start, size) {
		return new Uint8Array(this.#memory.buffer, start, size);
	}
	memory_span_x(type, start, size) {
		return new type(this.#memory.buffer, start, size);
	}

	memory_span_u8clamped(start, size) {
		return new Uint8ClampedArray(this.#memory.buffer, start, size);
	}

	load_ptr(at) { return new DataView(this.#memory.buffer).getUint32(start, true); }

	str(at, len) { return at ? new TextDecoder().decode(this.memory_span(at, len)) : undefined; }
	c_str(at) {
		if(!at) return undefined;
		let buffer = this.open_memory_span(at);
		for(let i = 0; i < buffer.length; i++)
			if(buffer[i] == 0)
				return new TextDecoder("utf8").decode(buffer.slice(0, i));
		throw new Error("unterminated C string");
	}
}
}