# FACET Manager / firmware protocol v2

Firmware `0.2.0-beta.1` introduced the second catalog protocol plus the legacy v1 actions. `0.2.0-beta.2` allows curated scenes and buttons that have never been activated (HA state `unknown`) while still rejecting unavailable/disconnected entities and unknown stateful controls. `0.2.0-beta.3` adds notification controls and correlated TTS request feedback; `0.2.0-beta.4` removed the extra menu tile; `0.2.0-beta.5` moves the single notification bell to the reserved upper-right family header and adds authoritative indoor sensor fields. The companion [ha-facet-panel](https://github.com/HerbertHe/ha-facet-panel) manages entity selection, labels, room grouping, sorting, favorites and optional notifications in Home Assistant. No new HTTP listener, extra token, Docker service or SD storage is required. Native API encryption and the per-device permission to call HA actions/events remain required.

## Catalog synchronization

The HA service names use the discovered ESPHome service prefix, e.g. `esphome.<actual_prefix>_catalog_begin_v2`. Do not assume the friendly name or hardcode a MAC suffix. On connect, after a control request, or when manually refreshing, the panel emits `esphome.facet_catalog_request` once, with `panel` set to `App.get_name()` (actual name including any suffix) and `protocol` set to the string `"2"`. A trusted companion checks the event's HA-injected device identity and the configured panel. HA controls when to send the next snapshot (also on state/configuration change).

| Action | Data |
| --- | --- |
| `catalog_begin_v2` | `token`: unique non-empty string, ≤128 bytes; `chunks`: integer 0–256 |
| `catalog_chunk_v2` | `token`, `index`: consecutive 0-based integer, `payload`: UTF-8 room JSON string ≤8192 bytes (optional final `!` delimiter for legacy HA templates) |
| `catalog_finish_v2` | Same `token` |
| `panel_context` | Existing weather/environment/mesh JSON payload, ≤8192 bytes (optional `!`); optional boolean `notice_tts` indicates configured, available on-demand TTS; optional `inside`, `humidity`, `co2` numeric/null fields independently own their indoor readings |

Example chunk (fictional):

```json
{"id":"living","name":"客厅","devices":[{"id":"light.example","name":"主灯","kind":"light","state":"off","features":0,"favorite":true,"brightness":null}]}
```

The same area may span multiple consecutive chunks, preserving order; its `name` must be consistent. Every entity ID must appear **once globally**. A shortcut uses `favorite: true`, not a second copy of the entity. The firmware supports up to 128 areas, 180 devices per area, 1024 devices total; identifiers and display strings are bounded. Device fields use the existing package schema (`id`, `name`, `kind`, `state`, `features`, `favorite`, `position`, `tilt`, `temperature`, `min`, `max`, `step`, `brightness`, `percentage`, `volume`, `fan_mode`, `modes`, `fans`); numeric unavailable values are `null`; `modes` and `fans` are arrays of strings. The Manager should expose only intended controllable entities, not diagnostics/configuration or technical virtual areas.

A missing, duplicate, out-of-order or malformed chunk invalidates the transaction. Mismatched tokens cannot replace an active snapshot. The panel commits only after all expected validated chunks and matching finish, rejects a transfer older than 30 seconds, and retains the last complete catalog on failure. An empty catalog is legitimate with `chunks: 0`. An identical complete snapshot still reconciles pending commands but does not rebuild the rendered catalog. Legacy actions `catalog_begin/chunk/finish` continue working until the first successful v2 snapshot; after that, legacy writes are ignored until reboot to avoid two sources alternately replacing the UI. **Disable the old YAML catalog automation before enabling Manager synchronization** (both paths still use `panel_context`, which is not versioned); to roll back, disable Manager, enable the package and reboot the panel. No catalog snapshot triggers an appliance action.

Each explicit indoor field (including JSON `null`) owns its reading until a subsequent context omits it; `null` and disconnect clear the value, while an absent field falls back to the previous local wizard sensor source. The Manager sends all three keys and uses only selected real HA sensors. Its QWeather Pro weather context supplies `weather_id`, `outside`, `condition` together, even when unavailable, taking precedence over old wizard subscriptions (no fallback to an arbitrary weather source).

## Command and notification behavior

A command issued by the panel uses the existing ESPHome native HA action pathway. An explicit HA service failure is a failure; pending or moving cover state is not completion. A button press, scene service or stop command accepted by HA is shown as sent, not actual physical success. Confirmable stateful commands wait for matching subsequent HA state, with a finite timeout (cover movement up to 45 seconds, other actions 10 seconds); uncertainty is not conflated with failure. HA can report assumed state, so confirmed state is not proof of physical execution. There is no automatic retry of a non-idempotent command. A stop command can interrupt a pending cover command for the same entity.

`show_notice_v2(message: string)` accepts up to 500 Unicode code points (≤2000 UTF-8 bytes). Messages remain in a bounded 20-item volatile queue; reception does not wake, switch or interrupt the current page. The notification bell has a dedicated 48-pixel-high target in the upper-right family header, separate from the title and tiles; Home retains its original weather layout without a bell. It opens the latest message and remains visible with no messages; there is no additional family-menu tile. Swipe horizontally for earlier ones and vertically for longer text. The speaker tile is available only when the panel is connected and Manager reports `notice_tts:true` in `panel_context`. Press it to request TTS (no automatic broadcast). The panel emits `esphome.facet_notice_read` with its `panel` name, `message` exactly as received and boot-scoped random-prefix/counter unique `request_id` (bounded string). Manager may call `notice_read_result(request_id: string, success: bool)` after the HA TTS action is accepted or failed; stale/mismatched replies are ignored, and a missing reply times out after five seconds as unconfirmed. Acceptance is not physical playback. Earlier firmware sends no request ID, so Manager can still accept that event without acknowledgement. The Manager validates the HA-injected device identity, checks the message was recently delivered, rate-limits requests and targets only the configured panel's HA announcement speaker/TTS entity. No TTS provider or cloud credentials live in firmware. Legacy `show_notice` remains available for old installations; the Manager uses only v2.

## Profiling and verification

Logs every 30 seconds:

- `facet_perf`: full UI tree rebuild count and mean/max microseconds, committed/unchanged/rejected catalog counters, gesture-to-tree-rebuild count and mean/max duration (not LCD or end-to-end latency), free PSRAM.
- `facet_lcd`: dirty flush rectangles, full panel transfers, mean/max transfer duration in microseconds.

AXS15231B QSPI still receives a continuous **full frame**, not unsupported LCD window updates. LVGL invalidation rectangles are merged into a persistent framebuffer, and the component loop sends at most one complete frame per iteration, with synchronous DMA completion before any buffer mutation. The clock label and forecast/alert scrolling update without recreating the UI tree. An unchanged catalog or context suppresses unnecessary redraws; this does not promise a particular FPS. Compare idle swipes, immediately post-command swipes and unchanged periodic synchronization on actual hardware before measuring improvement. In hardware tests also check DPP/Wi-Fi pages, speaker, native API, BLE proxy, OTA rollback, and no stale or partial catalog after an interrupted transfer.
