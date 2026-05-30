const inputKeyMap = {};

(() => {
	// Copy the enum contents from input.h here.
	const LogicalKeyEnum = `

	// Function row
	PK_ESCAPE,
	PK_F1,
	PK_F2,
	PK_F3,
	PK_F4,
	PK_F5,
	PK_F6,
	PK_F7,
	PK_F8,
	PK_F9,
	PK_F10,
	PK_F11,
	PK_F12,
	PK_PRINT,
	PK_SCROLL,
	PK_PAUSE,

	// Digit row
	PK_ROW_BEFORE, // US: ~/°/…, DE: ^/°
	PK_ROW_1,
	PK_ROW_2,
	PK_ROW_3,
	PK_ROW_4,
	PK_ROW_5,
	PK_ROW_6,
	PK_ROW_7,
	PK_ROW_8,
	PK_ROW_9,
	PK_ROW_0,
	PK_ROW_X_1, // US: dash/underscore, DE: ß/?
	PK_ROW_X_2, // US: =/+, DE: ´
	PK_BACKSPACE,

	// Upper letter row
	PK_TAB,
	PK_LETTERS0_1,  // Q
	PK_LETTERS0_2,  // W
	PK_LETTERS0_3,  // E
	PK_LETTERS0_4,  // R
	PK_LETTERS0_5,  // T
	PK_LETTERS0_6,  // Y/Z
	PK_LETTERS0_7,  // U
	PK_LETTERS0_8,  // I
	PK_LETTERS0_9,  // O
	PK_LETTERS0_10, // P
	PK_LETTERS0_11, // [/Ü
	PK_LETTERS0_12, // ]/+

	// Middle letter row
	PK_CAPSLOCK,
	PK_LETTERS1_1, // A
	PK_LETTERS1_2, // S
	PK_LETTERS1_3, // D
	PK_LETTERS1_4, // F
	PK_LETTERS1_5, // G
	PK_LETTERS1_6, // H
	PK_LETTERS1_7, // J
	PK_LETTERS1_8, // K
	PK_LETTERS1_9, // L
	PK_LETTERS1_10, // ;/Ö
	PK_LETTERS1_11, // '/Ä
	PK_LETTERS1_12, // DE: #, US: "\"
	PK_RETURN,

	// Lower letter row
	PK_SHIFT_LEFT,
	PK_LETTERS2_INTL_BEFORE, // DE: <
	PK_LETTERS2_1,  // Z/Y
	PK_LETTERS2_2,  // X
	PK_LETTERS2_3,  // C
	PK_LETTERS2_4,  // V
	PK_LETTERS2_5,  // B
	PK_LETTERS2_6,  // N
	PK_LETTERS2_7,  // M
	PK_LETTERS2_8,  // ,
	PK_LETTERS2_9,  // .
	PK_LETTERS2_10, // US: /, DE: -
	PK_SHIFT_RIGHT,

	// Control row
	PK_CTRL_LEFT,
	PK_META_LEFT,
	PK_ALT_LEFT,
	PK_SPACE,
	PK_ALT_GR,
	PK_META_RIGHT,
	PK_CONTEXT,
	PK_CTRL_RIGHT,

	// Control block
	PK_INSERT,
	PK_HOME,
	PK_PAGE_UP,
	PK_DELETE,
	PK_END,
	PK_PAGE_DOWN,

	PK_UP,
	PK_LEFT,
	PK_DOWN,
	PK_RIGHT,

	// Num block
	PK_NUM_LOCK,
	PK_NUM_0,
	PK_NUM_1,
	PK_NUM_2,
	PK_NUM_3,
	PK_NUM_4,
	PK_NUM_5,
	PK_NUM_6,
	PK_NUM_7,
	PK_NUM_8,
	PK_NUM_9,
	PK_NUM_ADD,
	PK_NUM_SUB,
	PK_NUM_MUL,
	PK_NUM_DIV,
	PK_NUM_EQUAL,
	PK_NUM_ENTER,
	PK_NUM_DECIMAL

	`.replaceAll(/\/\/.+/g, "").replaceAll(/\s/g, "").split(",");

	const LogicalKeyEnumMap = {};
	for(let i = 0; i < LogicalKeyEnum.length; i++)
		LogicalKeyEnumMap[LogicalKeyEnum[i]] = i;

	const mapping = {
		"Escape": "PK_ESCAPE",
		"Minus": "PK_ROW_X_1",
		"Backspace": "PK_BACKSPACE",
		"Backquote": "PK_ROW_BEFORE",
		"IntlBackslash": "PK_LETTERS2_INTL_BEFORE",
		"Slash": "PK_LETTERS2_10",
		"Semicolon": "PK_LETTERS1_10",
		"Quote": "PK_LETTERS1_11",
		"Backslash": "PK_LETTERS1_12",
		"BracketLeft": "PK_LETTERS0_11",
		"BracketRight": "PK_LETTERS0_12",
		"Tab": "PK_TAB",
		"Equal": "PK_ROW_X_2",
		"Enter": "PK_RETURN",
		"ControlLeft": "PK_CTRL_LEFT",
		"ShiftLeft": "PK_SHIFT_LEFT",
		"Comma": "PK_LETTERS2_8",
		"Period": "PK_LETTERS2_9",
		"ShiftRight": "PK_SHIFT_RIGHT",
		"NumpadMultiply": "PK_NUM_MUL",
		"AltLeft": "PK_ALT_LEFT",
		"Space": "PK_SPACE",
		"CapsLock": "PK_CAPSLOCK",
		"Pause": "PK_PAUSE",
		"ScrollLock": "PK_SCROLL",
		"NumpadSubtract": "PK_NUM_SUB",
		"NumpadAdd": "PK_NUM_ADD",
		"NumpadDecimal": "PK_NUM_DECIMAL",
		"PrintScreen": "PK_PRINT",
		"NumpadEqual": "PK_NUM_EQUAL",
		"NumpadDivide": "PK_NUM_DIV",
		"NumpadEnter": "PK_NUM_ENTER",
		"ControlRight": "PK_CTRL_RIGHT",
		"AltRight": "PK_ALT_GR",
		"NumLock": "PK_NUM_LOCK",
		"Home": "PK_HOME",
		"ArrowUp": "PK_UP",
		"PageUp": "PK_PAGE_UP",
		"ArrowLeft": "PK_LEFT",
		"ArrowRight": "PK_RIGHT",
		"End": "PK_END",
		"ArrowDown": "PK_DOWN",
		"PageDown": "PK_PAGE_DOWN",
		"Insert": "PK_INSERT",
		"Delete": "PK_DELETE",
		"MetaLeft": "PK_META_LEFT", "OSLeft": "PK_META_LEFT",
		"MetaRight": "PK_META_RIGHT", "OSRight": "PK_META_RIGHT",
		"ContextMenu": "PK_CONTEXT",
	};

	for(let key in mapping) {
		const mapped = LogicalKeyEnumMap[mapping[key]];
		if(mapped === undefined)
		{
			const error = `input.js:\n    unknown mapping ${mapping[key]} for ${key}`;
			alert(error);
			throw new Error(error);
		}
		inputKeyMap[key] = mapped;
	}

	{
		let i = 0;
		for(let row of ["QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM"])
		{
			let prefix = "PK_LETTERS" + i + "_";

			for(let c = 0; c < row.length; c++)
			{
				const key = "Key" + row[c];
				const name = prefix + (c+1);

				const mapped = LogicalKeyEnumMap[name];
				if(mapped === undefined)
				{
					const error = `input.js:\n    unknown mapping ${name} for ${key}`;
					alert(error);
					throw new Error(error);
				}
				mapping[key] = name;
				inputKeyMap[key] = mapped;
			}

			i++;
		}
	}

	for(let digit = 0; digit < 10; digit++)
		for(let prefix of [["Digit", "PK_ROW_"], ["Numpad", "PK_NUM_"]])
		{
			const key = prefix[0]+digit;
			const name = prefix[1]+digit;

			const mapped = LogicalKeyEnumMap[name];
			if(mapped === undefined)
			{
				const error = `input.js:\n    unknown mapping ${name} for ${key}`;
				alert(error);
				throw new Error(error);
			}
			mapping[key] = name;
			inputKeyMap[key] = mapped;
		}

	for(let digit = 1; digit <= 12; digit++)
	{
		const key = "F"+digit;
		const name = "PK_F"+digit;

		const mapped = LogicalKeyEnumMap[name];
		if(mapped === undefined)
		{
			const error = `input.js:\n    unknown mapping ${name} for ${key}`;
			alert(error);
			throw new Error(error);
		}
		mapping[key] = name;
		inputKeyMap[key] = mapped;
	}

	for(let key in LogicalKeyEnumMap)
	{
		let found = false;
		for(let mapping in inputKeyMap)
			if(inputKeyMap[mapping] === LogicalKeyEnumMap[key])
			{
				found = true;
				break;
			}
		if(!found)
		{
			const error = `input.js:\n    unmapped key ${key} (${LogicalKeyEnumMap[key]})`;
			alert(error);
			throw new Error(error);
		}
	}

	function modifiers(e)
	{
		let alt = e.altKey ? 0x01 : 0;
		let shift = e.shiftKey ? 0x02 : 0;
		let ctrl = e.ctrlKey ? 0x04 : 0;
		let sup3r = e.metaKey ? 0x08 : 0;
		return alt | shift | ctrl | sup3r;
	}

	wasmApp.then(wasmApp => { if(wasmApp.on_keydown) window.addEventListener("keydown", (e) => {
		if(e.code in inputKeyMap)
		{
			let ch = (e.key.length == 1) ? e.key.charCodeAt(0) : 0;
			let mods = modifiers(e);
			if(wasmApp.on_keydown(LogicalKeyEnumMap[mapping[e.code]], ch, mods))
				{ e.stopPropagation(); e.preventDefault(); }
		} else {
			console.error(`PRESSED unmapped key ${e.code} (${e.key})`);
		}
	}); });

	wasmApp.then(wasmApp => { if(wasmApp.on_keyup) window.addEventListener("keyup", (e) => {
		if(e.code in inputKeyMap)
		{
			let mods = modifiers(e);
			let ch = (e.key.length == 1) ? e.key.charCodeAt(0) : 0;
			if(wasmApp.on_keyup(LogicalKeyEnumMap[mapping[e.code]], ch, mods))
				{ e.stopPropagation(); e.preventDefault(); }
		} else {
			console.error(`RELEASED unmapped key ${e.code} (${e.key})`);
		}
	}); });

	wasmApp.then(wasmApp => {
		let suppress_context = false;
		if(wasmApp.on_mouse_press)
		{
			document.addEventListener("mousedown", (e) => {
				if(wasmApp.on_mouse_press(e.button, e.offsetX, e.offsetY, modifiers(e)))
				{
					e.stopPropagation();
					e.preventDefault();

					if(e.button == 2)
						suppress_context = true;
				}
			});
			document.addEventListener("contextmenu", (e) => {
				if(suppress_context) { e.preventDefault(); }
				suppress_context = false;
			});
		}
	});

	wasmApp.then(wasmApp => { if(wasmApp.on_mouse_release) document.addEventListener("mouseup", (e) => {
		wasmApp.on_mouse_release(e.button, e.offsetX, e.offsetY, modifiers(e));
	}); });

	wasmApp.then(wasmApp => { if(wasmApp.on_mouse_move) document.addEventListener("pointerrawupdate", (e) => {
		//console.log("on_mouse_move", e.button, e.offsetX, e.offsetY, modifiers(e));
		wasmApp.on_mouse_move(e.offsetX, e.offsetY, modifiers(e));
	}); });
})();
