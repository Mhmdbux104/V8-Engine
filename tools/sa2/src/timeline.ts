import { color,toCSS,darken } from './color'
  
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

function colorForType(colors_for_type, type) {
  return colors_for_type[type] ?? color(0x99,0x99,0x99);
}

export function drawTimeline(start, width, height, px_to_ns, canvas, ctx, timeline_by_depth, selected_slice, colors_for_type) {
  let end = start + width * px_to_ns;
  if (!ctx) return;

  canvas.width = width;
  canvas.height = height;
  canvas.style.width = width + "px";
  canvas.style.height = height + "px";

  let start_time = performance.now();
  let rect_count = 0;
  let fade_count = 0;
  let group_count = 0;

  let labels_skipped = 0;
  let labels_rejected = 0;
  let labels_truncated = 0;
  let labels_full = 0;
  ctx.clearRect(0, 0, width, height);

  ctx.textBaseline = "middle";
  ctx.font = "10px monospace";
  let letter_width = ctx.measureText('m').width;

  let labels = [];

  let current_color = null;
  let current_alpha = 1;
  for (let depth = 0; depth < timeline_by_depth.length; ++depth) {
    const timeline_at_depth = timeline_by_depth[depth];
    let first_visible = 0;
    for (; first_visible < timeline_at_depth.length; ++first_visible) {
      if (timeline_at_depth[first_visible].end >= start) break;
    }

    const y = depth * 15;
    for (let i = first_visible; i < timeline_at_depth.length; ++i) {
      const timeline_entry = timeline_at_depth[i];
      if (timeline_entry.start > end) {
        break;
      }
      const x = (timeline_entry.start - start) / px_to_ns;
      const x_end = (timeline_entry.end - start) / px_to_ns;
      let width = x_end - x;

      let color = colorForType(colors_for_type, timeline_entry.type);
      if (color !== current_color) {
        current_color = color;
        ctx.fillStyle = toCSS(color);
      }
      let first_rect = i;
      let last_rect = i + 1;

      if (width > 4) {
        let label;
        if (typeof timeline_entry.entry == "number") {
          label = `${timeline_entry.type}: 0x${timeline_entry.entry.toString(
            16
          )}`;
        } else if (timeline_entry.entry.func?.functionName) {
          label = timeline_entry.entry.func.functionName;
        } else if (timeline_entry.entry.name) {
          label = `${timeline_entry.type}: ${timeline_entry.entry.name}`;
        } else {
          label = timeline_entry.type;
        }
        //let label_width = ctx.measureText(label).width;
        let label_width = letter_width * label.length;
        // ctx.measureText(label).width;
        if (label_width > width - 4) {
          // let lower_length_bound = 0;
          // let upper_length_bound = label.length - 1;
          // while (1 + lower_length_bound < upper_length_bound) {
          //   const l =
          //     lower_length_bound +
          //     ((upper_length_bound - lower_length_bound) >> 1);
          //   label_width = ctx.measureText(label.substring(0, l) + "…").width;
          //   if (label_width > width - 4) {
          //     upper_length_bound = l;
          //   } else {
          //     lower_length_bound = l;
          //   }
          // }
          let lower_length_bound = Math.floor((width - 4) / letter_width) - 1;
          if (lower_length_bound > 0) {
            labels_truncated++;
            labels.push({
              x: x + 2,
              y: y + 14 / 2,
              label: label.substring(0, lower_length_bound) + "…"
            });
          } else {
            labels_rejected++;
          }
        } else {
          labels_full++;
          labels.push({
            x: x + 2,
            y: y + 14 / 2,
            label: label
          });
        }
      } else {
        labels_skipped++;
      }

      if (width < 2) {
        let group_end = x_end;
        for (; last_rect < timeline_at_depth.length; ++last_rect) {
          const next_timeline_entry = timeline_at_depth[last_rect];
          const next_x = (next_timeline_entry.start - start) / px_to_ns;
          if (next_x > group_end + 0.5) break;
          let next_color = colorForType(colors_for_type, next_timeline_entry.type);
          if (next_color !== color) break;
          const new_group_end = (next_timeline_entry.end - start) / px_to_ns;
          if (new_group_end - x > 2) break;
          group_end = new_group_end;
        }
        if (last_rect > i + 1) {
          group_count++;
          width = group_end - x;
          i = last_rect - 1;
        }
      }

      rect_count++;
      // if (width < 2) {
      //   const alpha = Math.max(0.1, Math.min(1, width / 2))
      //   if (current_alpha !== alpha) ctx.globalAlpha = current_alpha = alpha;
      //   ctx.fillRect(x, y, 2, 14);
      //   fade_count++;
      // } else {
        if (current_alpha !== 1) ctx.globalAlpha = current_alpha = 1;
        ctx.fillRect(x, y, Math.max(widthWithPadding(width),0.5), 14);
      // }
    }
  }

  ctx.globalAlpha = current_alpha = 1;
  ctx.fillStyle = "rgba(0,0,0,0.8)";
  for (const {x,y,label} of labels) {
    ctx.fillText(label, x, y);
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
        if (timeline_entry.start > end) {
          break;
        }
        if (!sliceMatches(timeline_entry, selected_slice)) continue;
        const x = (timeline_entry.start - start) / px_to_ns;
        const x_end = (timeline_entry.end - start) / px_to_ns;
        let width = x_end - x;
        let color = colorForType(colors_for_type, timeline_entry.type);
        if (color !== current_color) {
          current_color = color;
          ctx.strokeStyle = toCSS(darken(color, 0.6));
        }
        ctx.strokeRect(
          Math.round(x) + 0.5,
          Math.round(y) + 0.5,
          Math.round(widthWithPadding(width - 1)),
          14 - 1
        );
      }
    }
  }
  const latestDrawTime = performance.now() - start_time;

  return {
    rect_count,
    fade_count,
    group_count,
    labels_skipped,
    labels_rejected,
    labels_truncated,
    labels_full,
    latestDrawTime,
  }
}
