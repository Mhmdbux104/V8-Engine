<script lang="ts">
  import { Profile } from "../../profile.mjs";
import Timeline from "./Timeline.svelte";

  export let file : File = null;
  let processed = 0;
  let done = false;

  let width = 800;
  let px_to_ns = 1;

  let start = 0;

  processFile(file);

  async function forLinesOf(reader, callback, tick) {
    let remainder = "";
    let deadline = performance.now() + 1000;
    for (;;) {
      const { value: chunk, done: readerDone } = await reader.read();
      if (chunk) {
        if (
          navigator.scheduling?.isInputPending?.({ includeContinuous: true }) ||
          deadline < performance.now()
        ) {
          tick();
          await new Promise((resolve) => setTimeout(resolve, 0));
          deadline = performance.now() + 1000;
        }
        processed += chunk.length;

        const lines = chunk.split("\n");
        if (lines.length == 1) {
          remainder += lines.length;
        } else {
          if (callback(remainder + lines[0]) === false) return;
          for (let i = 1; i < lines.length - 1; ++i) {
            if (callback(lines[i]) === false) return;
          }
          remainder = lines[lines.length - 1];
        }
      }
      if (readerDone) break;
    }
    done = true;
    if (remainder) {
      if (callback(remainder) === false) return;
    }
  }

  function processStack(pc, func, stack) {
    const fullStack = func ? [pc, func] : [pc];
    let prevFrame = pc;
    for (let i = 0, n = stack.length; i < n; ++i) {
      const frame = stack[i];
      const firstChar = frame.charAt(0);
      if (firstChar == "+" || firstChar == "-") {
        // An offset from the previous frame.
        prevFrame += parseInt(frame, 16);
        fullStack.push(prevFrame);
      } else if (firstChar != "o") {
        // Filter out possible 'overflow' string.
        fullStack.push(parseInt(frame, 16));
      } else {
        console.error(`dropping: ${frame}`);
      }
    }
    return fullStack;
  }

  const profile = new Profile();
  let timeline = [];
  let max_stack = 0;
  let px_to_ns_was_modified = false;

  async function processFile(file) {
    const stream = file.stream().pipeThrough(new TextDecoderStream());

    let last_timestamp = 0;
    const current_stack = [];

    await forLinesOf(stream.getReader(), (line) => {
      const split = line.split(",");
      switch (split[0]) {
        case "code-creation": {
          const type = split[1];
          const kind = parseInt(split[2]);
          const timestamp = parseInt(split[3]);
          const start = parseInt(split[4]);
          const size = parseInt(split[5]);
          const name = split[6];
          const maybe_func = split.slice(7);

          last_timestamp = timestamp;
          if (maybe_func.length) {
            const funcAddr = parseInt(maybe_func[0]);
            //stateName = maybe_func[1] ?? '';
            const state = Profile.parseState(maybe_func[1]);
            profile.addFuncCode(
              type,
              name,
              timestamp,
              start,
              size,
              funcAddr,
              state
            );
          } else {
            profile.addCode(type, name, timestamp, start, size);
          }
          break;
        }
        case "code-move": {
          const from = parseInt(split[1]);
          const to = parseInt(split[2]);
          profile.moveCode(from, to);
          break;
        }
        case "sfi-move": {
          const from = parseInt(split[1]);
          const to = parseInt(split[2]);
          profile.moveFunc(from, to);
          break;
        }
        case "code-delete": {
          const start = parseInt(split[1]);
          profile.deleteCode(start);
          break;
        }
        case "shared-library": {
          const name = split[1];
          const start = parseInt(split[2]);
          const end = parseInt(split[3]);
          const aslr_slide = parseInt(split[4]);
          profile.addLibrary(name, start, end);
          break;
        }
        case "tick": {
          let pc = parseInt(split[1]);
          const time_ns = parseInt(split[2]);
          const is_external_callback = parseInt(split[3]);
          let tos_or_external_callback = parseInt(split[4]);
          const vmState = parseInt(split[5]);
          const stack = split.slice(6);

          if (is_external_callback) {
            // Don't use PC when in external callback code, as it can point
            // inside callback's code, and we will erroneously report
            // that a callback calls itself. Instead we use tos_or_external_callback,
            // as simply resetting PC will produce unaccounted ticks.
            pc = tos_or_external_callback;
            tos_or_external_callback = 0;
          } else if (tos_or_external_callback) {
            // Find out, if top of stack was pointing inside a JS function
            // meaning that we have encountered a frameless invocation.
            const func_entry = this._profile.findEntry(tos_or_external_callback);
            if (!func_entry?.isJSFunction?.()) {
              tos_or_external_callback = 0;
            }
          }
          const entry_stack = profile.recordTick(
            time_ns,
            vmState,
            processStack(pc, tos_or_external_callback, stack)
          );

          function type(vmState, entry) {
            if (vmState == Profile.VMState.IDLE) {
              return 'Idle';
            }
            if (typeof entry === 'number') {
              // TODO(cbruni): Handle VmStack and native ticks better.
              return 'Other';
            }
            if (entry?.state !== undefined) {
              return 'JS ' + Profile.getKindFromState(entry.state);
            }
            if (vmState) return Profile.vmStateString(vmState);
            return 'Other';
          }

          let first_mismatch = current_stack.length;
          for (let i = 0; i < current_stack.length; ++i) {
            if (
              i >= entry_stack.length ||
              current_stack[i].entry != entry_stack[i]
            ) {
              first_mismatch = i;
              break;
            }
          }
          for (let i = first_mismatch; i < current_stack.length; ++i) {
            current_stack[i].end = time_ns;
          }
          current_stack.length = first_mismatch;
          for (let i = first_mismatch; i < entry_stack.length; ++i) {
            const timeline_entry = {
              start: time_ns, 
              end: time_ns,
              depth: i,
              entry: entry_stack[i],
              type: type(vmState, entry_stack[i]),
              vmState: vmState
            };
            current_stack.push(timeline_entry);
            timeline.push(timeline_entry);
          }

          break;
        }
      }
    }, ()=>{
      timeline = [...timeline];

      if (timeline.length > 0) {
        if (!px_to_ns_was_modified) {
          px_to_ns = (timeline[timeline.length - 1].end - timeline[0].start) / width;
        }
        start = timeline[0].start;
        const sorted_timeline = [...timeline].sort((a,b)=>a.depth-b.depth);
        max_stack = sorted_timeline[Math.floor((sorted_timeline.length-1) * 0.99)]?.depth ?? 1;
      }
    });
    timeline = [...timeline];

    if (timeline.length > 0) {
      if (!px_to_ns_was_modified) {
        px_to_ns = (timeline[timeline.length - 1].end - timeline[0].start) / width;
      }
      start = timeline[0].start;
      const sorted_timeline = [...timeline].sort((a,b)=>a.depth-b.depth);
      max_stack = sorted_timeline[Math.floor((sorted_timeline.length-1) * 0.99)]?.depth ?? 1;
    }

  }

  let timelinediv;
  let mouse_x = 0;
  let mouse_y = 0;
  let mouse_down_x = 0;
  let mouse_down_y = 0;
  let start_at_drag = 0;
  let is_down = false;
  function handleMouseDown(e) {
    const rect = timelinediv.getBoundingClientRect();
		let x = e.clientX - rect.left;
		let y = e.clientY - rect.top;
    if (!is_down && e.button == 0) {
      mouse_down_x = x;
      mouse_down_y = y;
      start_at_drag = start;
      is_down = true;
    }
  }
  function handleMouseUp(e) {
    const rect = timelinediv.getBoundingClientRect();
		let x = e.clientX - rect.left;
		let y = e.clientY - rect.top;
    if (is_down && e.button == 0) {
      start = start_at_drag + mouse_down_x*px_to_ns - x*px_to_ns;
      is_down = false;
    }
  }
  function handleMouseMove(e) {
    const rect = timelinediv.getBoundingClientRect();
		mouse_x = e.clientX - rect.left;
		mouse_y = e.clientY - rect.top;

    if (is_down) {
      start = start_at_drag + mouse_down_x*px_to_ns - mouse_x*px_to_ns;
    }
  }
  function handleMouseWheel(e) {
    console.log(e,mouse_x, mouse_y);
    e.preventDefault();
    const old_px_to_ns = px_to_ns;
    px_to_ns *= Math.pow(1.02, e.deltaY);
    px_to_ns_was_modified = true;

    // old_mouse_t = old_start + mouse_x * old_px_to_ns
    // new_mouse_t = new_start + mouse_x * new_px_to_ns
    //
    // old_mouse_t = new_mouse_t
    // => old_start + mouse_x * old_px_to_ns = new_start + mouse_x * new_px_to_ns
    // => new_start = old_start + mouse_x * old_px_to_ns - mouse_x * new_px_to_ns
    start = start + mouse_x*old_px_to_ns - mouse_x*px_to_ns;
  }
</script>

<p>Processed {processed} {#if done}(done){/if}</p>

<div bind:this={timelinediv} bind:clientWidth={width} on:mouseup={handleMouseUp} on:mousedown={handleMouseDown} on:mousemove={handleMouseMove} on:wheel={handleMouseWheel}>
  <Timeline {timeline} {px_to_ns} {start} {width} height={Math.max(10,max_stack)*15+7} />
</div>