<script lang="ts">
  import { onMount, onDestroy } from 'svelte';
  import { CSSColor } from '../../system-analyzer/view/helper.mjs'

  export let timeline;
  export let start;
  export let px_to_ns;
  export let width;
  export let height;
  
  let canvas;
  let ctx = null;
  let latestDrawTime = 0;
  let rect_count = 0;
  let group_count = 0;
  
  let timeline_by_depth;
  $: {
    timeline_by_depth = [];
    for (const timeline_entry of timeline) {
      const d = timeline_entry.depth;
      if (timeline_by_depth.length <= d) {
        timeline_by_depth.push([]);
        if (timeline_by_depth.length <= d) {
          throw new Error("Entries not in depth order");
        }
      }
      timeline_by_depth[d].push(timeline_entry);
    }
  }

  function* color_cycle() {
    const color_list_base = [
      "#aedc6e",
      "#d26edc",
      "#dc9b6e",
      "#bb86fc",
      "#dc6eae",
      "#6e77dc",
      "#03dac6",
      "#eeff41",
    ];
    while (true) {
      for (const color of color_list_base) {
        yield color;
      }
      for (const color of color_list_base) {
        yield CSSColor.darken(color);
      }
    }
  }
  
  let colors_for_type = new Map();
  $ : {
    colors_for_type.clear();
    const cs = color_cycle();
    for (const timeline_entry of timeline) {
      const type = timeline_entry.type;
      if (!colors_for_type.has(type)) {
        colors_for_type.set(type, cs.next().value);
      }
    }
  }

  function colorForType(type) {
    return colors_for_type.get(type) ?? '#999999';
  }

  let next_frame_request = null;
  function maybeRequestAnimationFrame(callback) {
    if (next_frame_request === null) {
      next_frame_request = requestAnimationFrame(async (time)=>{
        try {
          await callback(time);
        } finally {
          next_frame_request = null;
        }
      });
    }
  }

  let selected_slice = null;

  function sliceMatches(slice1, slice2) {
    if (slice1 === slice2) return true;
    if (slice1.entry === slice2.entry) return true;
    if (!slice1.entry.func) return false;
    if (slice1.entry.func === slice2.entry.func) return true;
    return false;
  }

  function widthWithPadding(w) {
    if (w >= 4) return (w - 1);
    if (w < 2) return (w);
    // 2*m+c = 2
    // 4*m+c = 4-1
    // => 2*m = 4-1-2 = 1 => m = 0.5
    // => 2*0.5+c = 2 => c = 1
    return w*0.5 + 1;
  }

  $ : maybeRequestAnimationFrame(()=>{
      let end = start + width*px_to_ns;
      if (!ctx) return;

      canvas.width = width;
      canvas.height = height;
      canvas.style.width = width+"px";
      canvas.style.height = height+"px";
      
      let start_time = performance.now();
      rect_count = 0;
      group_count = 0;
      ctx.clearRect(0, 0, width, height);
      
      let current_color = null;
      for (let depth = 0; depth < timeline_by_depth.length; ++depth) {
        const timeline_at_depth = timeline_by_depth[depth];
        let first_visible = 0;
        for (; first_visible < timeline_at_depth.length; ++first_visible) {
          if (timeline_at_depth[first_visible].end >= start) break;
        }

        const y = depth * 15;
        for (let i = first_visible; i < timeline_at_depth.length; ++i) {
          const timeline_entry = timeline_at_depth[i];
          if (timeline_entry.start > end) { break; }
          const x = (timeline_entry.start - start)/px_to_ns;
          const x_end = (timeline_entry.end - start)/px_to_ns;
          let width = x_end - x;

          let color = colorForType(timeline_entry.type); 
          if (color !== current_color) {
            current_color = color;
            ctx.fillStyle = color;
          }
          let first_rect = i;
          let last_rect = i + 1;

          if (width < 2) {
            let group_end = x_end;
            for (; last_rect < timeline_at_depth.length; ++last_rect) {
              const next_timeline_entry = timeline_at_depth[last_rect];
              const next_x = (next_timeline_entry.start - start)/px_to_ns;
              if (next_x > group_end+0.5) break;
              let next_color = colorForType(next_timeline_entry.type);
              if (next_color !== color) break;
              const new_group_end = (next_timeline_entry.end - start)/px_to_ns;
              if ((new_group_end - x) > 2) break;
              group_end = new_group_end;
            }
            if (last_rect > i + 1) {
              group_count++;
              width = group_end - x;
              i = last_rect - 1;
            }
          }

          rect_count++;
          if (width < 2) {
            ctx.globalAlpha = Math.max(0.1,Math.min(1, width/2));
            ctx.fillRect(x, y, 2, 14);
            ctx.globalAlpha = 1;
          } else {
            ctx.fillRect(x, y, widthWithPadding(width), 14);
          }
        }
      }

      ctx.fillStyle = 'rgba(0,0,0,0.8)';
      ctx.textBaseline = "middle";
      ctx.font = '10px monospace';
      for (let depth = 0; depth < timeline_by_depth.length; ++depth) {
        const timeline_at_depth = timeline_by_depth[depth];
        let first_visible = 0;
        for (; first_visible < timeline_at_depth.length; ++first_visible) {
          if (timeline_at_depth[first_visible].end >= start) break;
        }

        const y = depth * 15;
        for (let i = first_visible; i < timeline_at_depth.length; ++i) {
          const timeline_entry = timeline_at_depth[i];
          if (timeline_entry.start > end) { break; }
          const x = (timeline_entry.start - start)/px_to_ns;
          const x_end = (timeline_entry.end - start)/px_to_ns;
          let width = x_end - x;
          if (width <= 4) continue;

          let label;
          if (typeof timeline_entry.entry == 'number') {
            label = `${timeline_entry.type}: 0x${timeline_entry.entry.toString(16)}`;
          } else if (timeline_entry.entry.func?.functionName) {
            label = timeline_entry.entry.func.functionName;
          } else if (timeline_entry.entry.name) {
            label = `${timeline_entry.type}: ${timeline_entry.entry.name}`;
          } else {
            label = timeline_entry.type;
          }
          let m = ctx.measureText(label);
          if (m.width > width - 4) {
            while (label.length > 0) {
              label = label.substring(0, label.length-1);
              if (label.length == 0) break;
              m = ctx.measureText(label + "…");
              if (m.width <= width - 4) {
                label = label + "…";
                break;
              }
            }
          }
          if (label.length > 0) {
            ctx.fillText(label, x+2, y + 14/2);
          }
        }
      }
      if (selected_slice !== null) {
        let current_color = null;
        for (let depth = 0; depth < timeline_by_depth.length; ++depth) {
          const y = depth * 15;
          const timeline_at_depth = timeline_by_depth[depth];
          let first_visible = 0;
          for (; first_visible < timeline_at_depth.length; ++first_visible) {
            if (timeline_at_depth[first_visible].end >= start) break;
          }
          for (let i = first_visible; i < timeline_at_depth.length; ++i) {
            const timeline_entry = timeline_at_depth[i];
            if (timeline_entry.start > end) { break; }
            if (!sliceMatches(timeline_entry, selected_slice)) continue;
            const x = (timeline_entry.start - start)/px_to_ns;
            const x_end = (timeline_entry.end - start)/px_to_ns;
            let width = x_end - x;
            let color = colorForType(timeline_entry.type); 
            if (color !== current_color) {
              current_color = color;
              ctx.strokeStyle = CSSColor.darken(color,-80);
            }
            ctx.strokeRect(Math.round(x)+0.5, Math.round(y)+0.5, Math.round(widthWithPadding(x_end-x-1)), 14-1);
          }
        }
      }
      latestDrawTime = performance.now() - start_time;
    });

  function mouseMove(e : MouseEvent) {
    const rect = e.target.getBoundingClientRect();
		const x = e.clientX - rect.left;
		const y = e.clientY - rect.top;

    const t = start + x*px_to_ns;
    const d = Math.floor(y / 15);
    
    selected_slice = null;
    for (let i = 0; i < timeline.length; ++i) {
      const timeline_entry = timeline[i];
      if (timeline_entry.start <= t && t <= timeline_entry.end) {
        if (timeline_entry.depth === d) {
          selected_slice = timeline_entry;
          break;
        }
      }
      if (timeline_entry.start > t) break;
    }
  }

  onMount(() => {
    ctx = canvas.getContext('2d');
    canvas.width = width;
    canvas.height = height;
    canvas.style.width = width+"px";
    canvas.style.height = height+"px";
  });

  onDestroy(() => {
    if (next_frame_request != null) {
      cancelAnimationFrame(next_frame_request);
    } 
  });

</script>

<canvas bind:this={canvas} on:mousemove={mouseMove}></canvas>
draw: {latestDrawTime}ms ({timeline.length} slices, {rect_count} rectangles, of which {group_count} groups)

<pre>
  {JSON.stringify(selected_slice, null, 2)}
</pre>