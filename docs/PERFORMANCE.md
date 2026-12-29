# Performance Plan

**Status:** Targets are proposals; no benchmarks have been run.

## Initial product targets to approve

- Stable target: 1920×1080 at 30 FPS on a documented wired LAN reference setup.
- Stretch target: 1920×1080 at 60 FPS on hardware that supports it.
- Interactive responsiveness target: establish a numeric p50/p95 input-to-visible-response budget after defining reference hardware and measurement method.
- Report route type (direct/TURN), frame rate, dropped frames, bitrate, CPU, memory, and stage timing. Do not describe unmeasured performance as low latency or hardware accelerated.

## Measurement pipeline

Instrument timestamps at capture, encode submission/completion, send, receive, decode completion, and render presentation. Measure local input timestamp to corresponding visible response using a controlled visual target and high-speed capture or a validated instrumentation method. Report p50, p95, p99, sample count, run length, resolution, codec, network shaping, route type, CPU/GPU, and thermals.

Measure at least: LAN direct; internet direct; TURN relay; constrained bandwidth; packet loss/jitter; software codec fallback; hardware encode/decode where available. Separate warm-up from steady state and repeat runs. Keep test content synthetic.

## Optimization order

First establish correctness and baseline measurements. Then identify the dominant stage, make one change, repeat the same measurements, and check resource use and quality. Use bounded queues and prioritize current frames/input responsiveness over stale backlog. Do not optimize by weakening encryption, permission checks, or error handling.

## Reference hardware and status

The current known development host is a single Apple Silicon Mac. There is no identified Linux x86_64 lab or Intel Mac, and therefore no cross-platform benchmark baseline. The project owner must select reference systems and accept numeric latency/resource targets before performance claims are made.
