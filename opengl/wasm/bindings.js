(() => {
// next steps: split bindings into env (imports into the WASM app) / ext (js-side extensions to WASM app).
// All imports need to check whether they are async: fn.constructor.name == "AsyncFunction"
// When calling a WASM function from js, we need WebAssembly.promising() if it uses a Promise, but we do not want to use it if it doesn't. We can abuse the fact that it will trap on the first call if it is not properly wrapped. So we create a proxy call that will replace itself after the first call, either with Promising, or with the direct WASM function. This way, trap once, catch it, and then …
// actually, we want asynchronous and batchable syscalls to begin with. And if we do not own the main() function, we also do not need a blocking wait/poll.
// also, async is unable to have multiple ongoing executions, even if suspended, so it is essentially useless.

// So, we first want to make a syscall interface:
// - some commands are fire-and-forget, like GL calls. These can just be synchronous.
// - some have an immediate result, and batching/async would only be useful if we were to try to reduce boundary switches. These however would also benefit from having programmable logic that can execute sequential commands.
// - some are simply blocking and might need syncing or awaiting a result.

// So, we have two types of syscalls:
// - immediate, and/or fire-and-forget calls that we only issue, but do not wait for.
// - blocking, with a wakeup.

const syscalls = {
	module_panicked(_msg, m, _file, f, line, _fun, fn) {
		const msg = (new TextDecoder()).decode(this.memory_span(_msg, m)).trim();
		const file = (new TextDecoder()).decode(this.memory_span(_file, f));
		const fun = (new TextDecoder()).decode(this.memory_span(_fun, fn));
		console.error("panic: " + msg, {in: fun + "()", [file]: line});
		if("alert" in globalThis)
			alert("panic in " + fun + "(): " + msg + "\n\n        in "+file+":"+line);
	},

	invalidated_memory() { this.renew_memory_views(); },

	log_int(mem, size, v) {
		const msg = (new TextDecoder()).decode(this.memory_span(mem, size));
		console.info(`${msg}:`, v, `(0x${v.toString(16)})`);
	},

	requestTimerMs(ms, handlerFn, v1, v2) {
		window.setTimeout(() => this.__wasm_on_timer(handlerFn, v1, v2), ms);
	},

	on_input_event(e) { },

	set_window_title(txt, len)
	{
		const msg = (new TextDecoder()).decode(this.memory_span(txt, len));
		document.title = msg;
	},

	schedule_repaint(force) {
		this.schedule_repaint(force);
	}
};

const extensions = {
	// Call before instantiating the WASM module. This function creates the WebGL function bindings, baking the GL context into them.
	activate_context(gl) {
		const sys = bindings.syscalls;

		function toGl(name) { return "gl" + name.charAt(0).toUpperCase() + name.slice(1); }

		this.gl = gl;

		const UNIFORMFV_PERF_BUG = false; // glUniformfv is super bugged in the webgl2 version when a large array is supplied.
		const isWebGL2 = gl instanceof WebGL2RenderingContext;
		const isWebGL2Bug = isWebGL2 && !UNIFORMFV_PERF_BUG;

		sys["WEBGL_IS_V2"] = function() { return isWebGL2; };

		// pass through WebGL calls for linking.
		const calls = [
			"activeTexture",
			"generateMipmap",
			"enable", "disable", "isEnabled",
			"scissor",
			"blendFunc", "blendFuncSeparate",
			"blendEquation", "blendEquationSeparate",
			"blendColor",
			"sampleCoverage",
			"cullFace", "frontFace", "depthFunc", "stencilFunc",
			"colorMask",
			"clearColor", "clear", "viewport", "drawArrays", "drawElements",
			"flush", "finish",
			"enableVertexAttribArray", "disableVertexAttribArray",
			"vertexAttribPointer",
			"vertexAttrib1f", "vertexAttrib2f",
			"vertexAttrib3f", "vertexAttrib4f",
			"texParameteri"
		];
		for(let call of calls)
		{
			console.info("patching", toGl(call));
			sys[toGl(call)] = gl[call].bind(gl);
		}

		const glCreateBuffer = gl["createBuffer"].bind(gl);
		let buffers = [null];
		let buffers_free = [];
		sys["glGenBuffers"] = function(n, bufs) {
			let view = this.memory_view(bufs, 4*n);
			for(let i = 0; i < n; i++)
				if(buffers_free.length)
				{
					let id = buffers_free.pop();
					view.setUint32(4*i, id, true);
					buffers[id] = gl.createBuffer();
				} else {
					view.setUint32(4*i, buffers.push(glCreateBuffer())-1, true);
				}
		};
		const glDeleteBuffer = gl.deleteBuffer.bind(gl);
		sys["glDeleteBuffers"] = function(n, bufs) {
			let view = this.memory_view(bufs, 4*n);
			for(let i = 0; i < n; i++)
			{
				let id = view.getUint32(4*i, true);
				glDeleteBuffer(buffers[id]);
				buffers_free.push(id);
			}
		};
		const glBindBuffer = gl["bindBuffer"].bind(gl);
		sys["glBindBuffer"] = function(target, buffer) {
			glBindBuffer(target, buffers[buffer]);
		};

		const texImageTypes = [
			gl.UNSIGNED_BYTE, Uint8Array,
			gl.UNSIGNED_SHORT, Uint16Array,
			gl.UNSIGNED_SHORT_5_6_5, Uint16Array,
			gl.UNSIGNED_SHORT_5_5_5_1, Uint16Array,
			gl.UNSIGNED_SHORT_4_4_4_4, Uint16Array,
			gl.BYTE, Int8Array,
			gl.SHORT, Int16Array,
			gl.INT, Int32Array,
			gl.UNSIGNED_INT, Uint32Array,
			gl.HALF_FLOAT, Uint16Array,
			gl.UNSIGNED_INT_5_9_9_9_REV, Uint32Array,
			gl.UNSIGNED_INT_2_10_10_10_REV, Uint32Array,
			gl.UNSIGNED_INT_10F_11F_11F_REV, Uint32Array,
			gl.UNSIGNED_INT_24_8, Uint32Array,
		];
		function memType(type) {
			let mem_type = null;
			for(let i = 0; i < texImageTypes.length; i+=2)
				if(texImageTypes[i] == type)
					return texImageTypes[i+1];
			throw new Error(`unknown GL type 0x${type.toString(16)}`);
		}

		const glBufferData = gl.bufferData.bind(gl);
		sys["glBufferData"] = (gl instanceof WebGL2RenderingContext) ?
			function(target, size, data, usage) {
				glBufferData(target, this.memory, usage, data, size);
			} : function(target, size, data, usage) {
				glBufferData(target, this.memory_span(data, size), usage);
			};

		// glAllocBufferData(target, size, usage)
		sys["glAllocBufferData"] = glBufferData;
		const sys_glBufferData = sys["glBufferData"];
		const sys_glBindBuffer = sys["glBindBuffer"];
		sys["glNamedBuffer_bind"] = sys_glBindBuffer; // NOP on systems with named buffers.
		sys["glNamedBufferData_bind"] = function(target, buffer, size, data, usage) {
			sys_glBindBuffer(target, buffer);
			sys_glBufferData(target, size, data, usage);
		};
		sys["glNamedBufferData_nobind"] = function(target, buffer, size, data, usage) {
			sys_glBufferData(target, size, data, usage);
		};

		const glBufferSubData = gl.bufferSubData.bind(gl);
		sys["glBufferSubData"] = (gl instanceof WebGL2RenderingContext) ?
			function(target, offset, size, data) {
				glBufferSubData(target, offset, this.memory, data, size);
			} : function(target, offset, size, data) {
				glBufferSubData(target, offset, this.memory_span(data, size));
			};

		let ext;
		let ext_name;

		// instancing
		if(gl instanceof WebGL2RenderingContext) {
			console.info("WebGL2: ANGLE_instanced_arrays implicitly present");
			for(let call of ["drawArraysInstanced", "drawElementsInstanced"])
				sys[toGl(call)] = gl[call].bind(gl);
		} else if(ext = gl.getExtension(ext_name = "ANGLE_instanced_arrays")) {
			console.info("Detected WebGL extension", ext_name);
			for(let call of ["drawArraysInstanced", "drawElementsInstanced"])
				sys[toGl(call)] = ext[call + "ANGLE"].bind(ext);
		} else {
			console.warn("WebGL extension not present:", ext_name);
			for(let call of ["drawArraysInstanced", "drawElementsInstanced"])
				sys[toGl(call)] = function(...args) { sys[toGl(call)+"_fallback"](...args); };
		}

		// multiDraw
		if(ext = gl.getExtension(ext_name = "WEBGL_multi_draw")) {
			console.info("Detected WebGL extension", ext_name);
			const glMultiDrawArrays = ext.multiDrawArraysWEBGL.bind(ext);
			sys["glMultiDrawArrays"] = function(mode, firsts, lengths, count) {
				const mem = this.memory_span_x(Int32Array, 0);
				glMultiDrawArrays(mode, mem, firsts >> 2, mem, lengths >> 2, count);
			};

			const glMultiDrawElements = ext.multiDrawElementsWEBGL.bind(ext);
			sys["glMultiDrawElements"] = function(mode, lengths, type, startIndices, count) {
				const mem = this.memory_span_x(Int32Array, 0);
				glMultiDrawElements(mode,
					mem, lengths >> 2,
					type,
					mem, startIndices >> 2,
					count);
			};

			const glMultiDrawArraysInstanced = ext.multiDrawArraysInstancedWEBGL.bind(ext);
			sys["glMultiDrawArraysInstanced"] = function(mode, firsts, counts, instanceCounts, count) {
				const mem = this.memory_span_x(Int32Array, 0);
				glMultiDrawArraysInstanced(mode,
					mem, firsts >> 2,
					mem, counts >> 2,
					mem, instanceCounts >> 2,
					count);
			};

			const glMultiDrawElementsInstanced = ext.multiDrawElementsInstancedWEBGL.bind(ext);
			sys["glMultiDrawElementsInstanced"] = function(mode, counts, type, startIndices, instanceCounts, count) {
				const mem = this.memory_span_x(Int32Array, 0);
				glMultiDrawElementsInstanced(mode,
					mem, counts >> 2,
					type,
					mem, startIndices >> 2,
					mem, instanceCounts >> 2,
					count);
			};
		} else {
			console.warn("WebGL extension not present", ext_name);
			for(let call of ["multiDrawArrays", "multiDrawElements", "multiDrawArraysInstanced", "multiDrawElementsInstanced"])
			{
				const fallback = toGl(call)+"_fallback";
				sys[toGl(call)] = function(...args) { this[fallback](...args); };
			}
		}

		// glPolygonMode
		if(ext = gl.getExtension(ext_name = "WEBGL_polygon_mode")) {
			console.info("Detected WebGL extension", ext_name);
			for(let call of ["polygonMode"])
				sys[toGl(call)] = ext[call + "WEBGL"].bind(ext);
		} else {
			console.warn("WebGL extension not present:", ext_name);
			for(let call of ["polygonMode"])
				sys[toGl(call)] = function(...args) { };
		}

		// glTexImage2D
		{
		const glTexImage2D = gl.texImage2D.bind(gl);
		sys["glTexImage2D"] = function(
			target, level, internalformat,
			width, height,
			border,
			format, type, data)
		{
			const pixels = data !== 0 ? this.memory_span_x(memType(type), data) : null;
			glTexImage2D(target, level, internalformat, width, height, border, format, type, pixels);
		};
		}

		// glTexSubImage2D
		{
		const glTexSubImage2D = gl.texSubImage2D.bind(gl);
		sys["glTexSubImage2D"] = function(
			target, level,
			x, y, width, height,
			format, type, data)
		{
			console.assert(span_type, "unknown format");
			glTexSubImage2D(target, level, x, y, width, height, format, type, this.memory_span_x(memType(type), data));
		};
		}

		// shaders
		{
			function webglCreateShader({
				source, // source code.
				type}) // "VERTEX_SHADER" or "FRAGMENT_SHADER"
			{
				let shader = gl.createShader(gl[type]);
				gl.shaderSource(shader, source);
				gl.compileShader(shader);

				// If compilation status is false (failed), terminate.
				if(!gl.getShaderParameter(shader, gl.COMPILE_STATUS))
				{
					// Retrieve the compile error message.
					let errorMessage = gl.getShaderInfoLog(shader);

					// Terminate with an exception.
					throw new Error(`Compiling ${type} shader: ${errorMessage}`);
				}

				// Otherwise, return the shader.
				return shader;
			}

			function webglPrepareShaderProgram({
				// The source code of the vertex shader.
				vertSource,
				// The source code of the fragment shader.
				fragSource,
				// An array containing the names of all vertex attributes.
				vertexAttribs})
			{
				// create the two shaders.
				let vertex = webglCreateShader({source:vertSource, type:"VERTEX_SHADER"});
				let fragment = webglCreateShader({source:fragSource, type:"FRAGMENT_SHADER"});

				// create the shader program.
				let program = gl.createProgram();

				// associate both shaders with the shader program.
				gl.attachShader(program, vertex);
				gl.attachShader(program, fragment);

				// Compile the final shader program.
				gl.linkProgram(program);

				// we can now safely delete the shaders and keep the program.
				gl.detachShader(program, vertex);
				gl.detachShader(program, fragment);
				gl.deleteShader(vertex);
				gl.deleteShader(fragment);

				// Check for compilation errors.
				if(!gl.getProgramParameter(program, gl.LINK_STATUS))
				{
					// Retrieve the compile error message.
					let errorMessage = gl.getProgramInfoLog(program);

					throw new Error(`Linking shader program failed: ${errorMessage}`);
				}

				let attributes = {};
				for(let attr of vertexAttribs)
				{
					let location = gl.getAttribLocation(program, attr);
					if(location === -1)
						throw new Error(
							`Querying vertex attributes from shader program: no "${attr}" attribute. Typo?`);
					attributes[attr] = location;
				}

				return {program, attributes};
			}
		}

		// Uniforms / shader usage
		let activeShaderUniforms = [];
		const programs = [null];
		const programs_free = [];

		const glUseProgram = gl.useProgram.bind(gl);
		sys["glUseProgram"] = function(id) {
			let x = programs[id];
			glUseProgram(x.program);
			activeShaderUniforms = x.uniforms;
		};

		sys["glCompileShaderProgram"] = function(
				vx_src, vx_len,
				px_src, px_len,
				attrs_names, attr_locs, attr_len,
				uniform_names, uniform_locs, uniform_len)
		{
			const attrs = new Array(attr_len);
			const attr_names = this.memory_span_x(Uint32Array, attrs_names, attr_len);
			for(let i = 0; i < attr_len; i++)
			{
				const attr = this.c_str(attr_names[i]);
				attrs[i] = attr;
			}
			let { program, attributes } = webglPrepareShaderProgram({
				vertSource: this.str(vx_src, vx_len),
				fragSource: this.str(px_src, px_len),
				vertexAttribs: attrs
			});

			{
				let locs = this.memory_span_x(Uint32Array, attr_locs, attr_len);
				for(let i = 0; i < attr_len; i++)
				{
					console.info("vertex attribute", attrs[i], attributes[attrs[i]]);
					locs[i] = attributes[attrs[i]];
				}
			}

			let uniforms = [];
			{
				let names = this.memory_span_x(Uint32Array, uniform_names, uniform_len);
				let locs = this.memory_span_x(Uint32Array, uniform_locs, uniform_len);
				for(let i = 0; i < uniform_len; i++)
				{
					locs[i] = uniforms.length;
					const name = this.c_str(names[i]);
					console.log("Uniform", name, locs[i]);
					uniforms.push(gl.getUniformLocation(program, name));
				}
			}

			return programs.push({program, uniforms})-1;
		}

		const textures = [null];
		const textures_free = [];

		const glCreateTexture = gl.createTexture.bind(gl);
		sys["glGenTextures"] = function(num, handles) {
			const handles_v = this.memory_span_x(Uint32Array, handles, num);
			for(let i = 0; i < num; i++)
			{
				let tex = glCreateTexture();
				let id = (textures_free.length) ? textures_free.pop() : textures.push(tex)-1;
				handles_v[i] = id;
				textures[id] = tex;
			}
		};
		sys["glDeleteTextures"] = function(n, handles) {
			let view = this.memory_view(handles, 4*n);
			for(let i = 0; i < n; i++)
			{
				let id = view.getUint32(4*i, true);
				glDeleteTexture(textures[id]);
				textures[id] = undefined;
				textures_free.push(id);
			}
		};

		const glBindTexture = gl.bindTexture.bind(gl);
		sys["glBindTexture"] = function(target, handle) {
			glBindTexture(target, textures[handle]);
		};

		sys["glGetCurrentTexture2D"] = function() {
			let tex = gl.getParameter(gl.TEXTURE_BINDING_2D);

			return textures.indexOf(tex);
		};
		sys["glGetActiveTexture"] = function() {
			return gl.getParameter(gl.ACTIVE_TEXTURE);
		};

		for(let type of ["f", "i"])
		{
			const glUniform1 = gl["uniform1"+type].bind(gl);
			sys["glUniform1"+type] = function(slot, v0) {
				glUniform1(activeShaderUniforms[slot], v0);
			};

			const glUniform2 = gl["uniform2"+type].bind(gl);
			sys["glUniform2"+type] = function(slot, v0, v1) {
				glUniform2(activeShaderUniforms[slot], v0, v1);
			};

			const glUniform3 = gl["uniform3"+type].bind(gl);
			sys["glUniform3"+type] = function(slot, v0, v1, v2) {
				glUniform3(activeShaderUniforms[slot], v0, v1, v2);
			};

			const glUniform4 = gl["uniform4"+type].bind(gl);
			sys["glUniform4"+type] = function(slot, v0, v1, v2, v3) {
				glUniform4(activeShaderUniforms[slot], v0, v1, v2, v3);
			};
		}
		for(let _dim = 1; _dim <= 4; _dim++)
		{
			const dim = _dim;
			const glUniformfv = gl["uniform"+dim+"fv"].bind(gl);
			sys["glUniform"+dim+"fv"] = (isWebGL2Bug) ?
			function(slot, ptr) {
				glUniformfv(activeShaderUniforms[slot], this.memory_f32, ptr>>2, dim);
			} : function(slot, ptr) {
				glUniformfv(activeShaderUniforms[slot], this.memory_span_x(Float32Array, ptr, dim));
			};

			const glUniformiv = gl["uniform"+dim+"iv"].bind(gl);
			sys["glUniform"+dim+"iv"] = (isWebGL2Bug) ?
			function(slot, ptr) {
				glUniformiv(activeShaderUniforms[slot], this.memory_i32, ptr >> 2, dim);
			} : function(slot, ptr) {
				glUniformiv(activeShaderUniforms[slot], this.memory_span_x(Int32Array, ptr, dim));
			};
		}

		const glUniformMatrix4fv = gl.uniformMatrix4fv.bind(gl);
		sys["glUniformMatrix4fv"] = (isWebGL2Bug) ?
		function(slot, ptr) {
			glUniformMatrix4fv(
				activeShaderUniforms[slot],
				false,
				this.memory_f32, ptr >> 2, 16);
		} : function(slot, ptr) {
			glUniformMatrix4fv(
				activeShaderUniforms[slot],
				false, // WebGL 1 forbids "transpose" to be true
				this.memory_span_x(Float32Array, ptr, 16));
		};
		const glUniformMatrix3fv = gl.uniformMatrix3fv.bind(gl);
		sys["glUniformMatrix3fv"] = (isWebGL2Bug) ?
		function(slot, ptr) {
			glUniformMatrix3fv(
				activeShaderUniforms[slot],
				false,
				this.memory_f32, ptr >> 2, 9);
		} : function(slot, ptr) {
			glUniformMatrix3fv(
				activeShaderUniforms[slot],
				false, // WebGL 1 forbids "transpose" to be true
				this.memory_span_x(Float32Array, ptr, 9));
		};
		const glUniformMatrix2fv = gl.uniformMatrix2fv.bind(gl);
		sys["glUniformMatrix2fv"] = (isWebGL2Bug) ?
		function(slot, ptr) {
			glUniformMatrix2fv(
				activeShaderUniforms[slot],
				false,
				this.memory_f32,
				ptr >> 2, 4);
		} : function(slot, ptr) {
			glUniformMatrix2fv(
				activeShaderUniforms[slot],
				false, // WebGL 1 forbids "transpose" to be true
				this.memory_span_x(Float32Array, ptr, 4));
		};
	},

	schedule_repaint(force) {
		if(force) this.clean = false;
		if(this.scheduled) return;
		this.scheduled = true;
		window.___wasmApp = this;
		window.requestAnimationFrame(this.__raf);
	},

	__raf() { window.___wasmApp.scheduled = false; window.___wasmApp._repaint(); },

	on_tab_visibility(hidden)
	{
		// if we are intending to render, but the tab becomes hidden, we inform the next frame (whenever it happens) that it was delayed.
		if(hidden)
			if(this.scheduled)
				this._was_inactive_tab = true;
	},

	_repaint(last_frame_end) {
		if(this.rendering) return;
		if(this.clean) return;
		if(this.scheduled) return;
		this._frame_odd = !this._frame_odd;

		const c = document.getElementById("game");
		if(this.needs_resize) {
			c.width = window.innerWidth;
			c.height = window.innerHeight;
			console.log("canvas resize:", c.width, c.height);
			this.needs_resize = false;
		}


		
		let now = performance.now();

		let dt_ms = now - this._last_render_start;
		this._last_render_start = now;

		// if we were delayed because inactive tab, ignore skipped time.
		if(this._was_inactive_tab)
		{
			this._was_inactive_tab = false;
			dt_ms = now - last_frame_end;
		}

		this.rendering = true;
		// make sure to not overwrite requests to repaint that were issued during rendering.
		this.clean = true;
		this.clean &= this.on_frame(c.width, c.height, dt_ms * 1000 | 0); // dt_us
		this.rendering = false;


		if(!this.clean) this.schedule_repaint();
	}
};


Object.assign(bindings.syscalls, syscalls);
Object.assign(bindings.extensions, extensions);
})();
