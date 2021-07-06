<script lang="ts">
  import { onMount, onDestroy } from 'svelte';
  import { CSSColor } from '../../system-analyzer/view/helper.mjs'
  import { drawTimeline } from './timeline'
  import { color,darken } from './color'

  export let timeline;
  export let start;
  export let px_to_ns;
  export let width;
  export let height;
  
  let canvas;
  let ctx = null;
  let latestDrawTime = 0;
  let rect_count = 0;
  let fade_count = 0;
  let group_count = 0;
  
  let timeline_by_depth;
  $: {
    console.log("Calculating timeline by depth");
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
      color(0xae, 0xdc, 0x6e),
      color(0xd2, 0x6e, 0xdc),
      color(0xdc, 0x9b, 0x6e),
      color(0xbb, 0x86, 0xfc),
      color(0xdc, 0x6e, 0xae),
      color(0x6e, 0x77, 0xdc),
      color(0x03, 0xda, 0xc6),
      color(0xee, 0xff, 0x41),
    ];
    while (true) {
      for (const color of color_list_base) {
        yield color;
      }
      for (const color of color_list_base) {
        yield darken(color);
      }
    }
  }
  
  let colors_for_type = { __proto__: null };
  $ : {
    colors_for_type = { __proto__: null };
    const cs = color_cycle();
    for (const timeline_entry of timeline) {
      const type = timeline_entry.type;
      if (!colors_for_type[type]) {
        colors_for_type[type] = cs.next().value;
      }
    }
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

  let labels_skipped = 0;
  let labels_rejected = 0;
  let labels_truncated = 0;
  let labels_full = 0;

  $ : maybeRequestAnimationFrame(()=>{
    let result = drawTimeline(start, width, height, px_to_ns, canvas, ctx, timeline_by_depth, selected_slice, colors_for_type);
    if (result) {
      rect_count = result.rect_count;
      fade_count = result.fade_count;
      group_count = result.group_count;
      labels_skipped = result.labels_skipped;
      labels_rejected = result.labels_rejected;
      labels_truncated = result.labels_truncated;
      labels_full = result.labels_full;
      latestDrawTime = result.latestDrawTime;
    }
  });

  function mouseMove(e : MouseEvent) {
    const rect = e.target.getBoundingClientRect();
		const x = e.clientX - rect.left;
		const y = e.clientY - rect.top;

    const t = start + x*px_to_ns;
    const d = Math.floor(y / 15);
    
    for (let i = 0; i < timeline.length; ++i) {
      const timeline_entry = timeline[i];
      if (timeline_entry.start <= t && t <= timeline_entry.end) {
        if (timeline_entry.depth === d) {
          if (selected_slice !== timeline_entry) {
            selected_slice = timeline_entry;
          }
          return;
        }
      }
      if (timeline_entry.start > t) break;
    }
    selected_slice = null;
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
<p>draw: {latestDrawTime}ms ({timeline.length} slices, {rect_count} rectangles, of which {group_count} groups, {fade_count} faded)</p>

<p>labels: {labels_skipped} skipped, {labels_rejected} rejected, {labels_truncated} truncated, {labels_full} full</p>

<pre>
  {JSON.stringify(selected_slice, null, 2)}
</pre>