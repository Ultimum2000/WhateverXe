// Tiger Lake GT clock: wexgt=<bitmask> (0 or absent = off).
//  bit 0 (1): driver-requested frequency scaling, ported from Linux i915 gt/intel_rps.c
//             (torvalds/linux 741be8d29b7e, MIT, Copyright (c) 2019 Intel Corporation).
//  bit 1 (2): media power gating, WhateverXe #292 (i915 gt/intel_rc6.c gen11_rc6_enable).
//  bit 2 (4): observe only: the same register samples, no writes.
// Gen12 with execlists supports engine busy stats, so intel_rps_enable() picks
// intel_rps_set_timer(), not the RP threshold interrupts: rps_timer() compares
// engine busy time with fixed thresholds and rps_work() moves RPNSWREQ.
// This header holds the decisions only: no MMIO, no locks, no clock reads.
#ifndef kern_tgl_gtclock_hpp
#define kern_tgl_gtclock_hpp

#include <stdint.h>

namespace TGLGTClock {
enum : uint32_t { ArgRPS = 1, ArgMediaPG = 2, ArgObserve = 4, ArgMask = 7 };

constexpr uint32_t RPNSWREQ = 0xA008, RC_VIDEO_FREQ = 0xA00C, RP_CONTROL = 0xA024,
	RP_IDLE_HYSTERSIS = 0xA070, PMINTRMSK = 0xA168, RC_CONTROL = 0xA090, RC_STATE = 0xA094,
	MEDIA_PG_IDLE_HYSTERESIS = 0xA0C4, RENDER_PG_IDLE_HYSTERESIS = 0xA0C8, PG_ENABLE = 0xA210,
	VEBOX_VDBOX_DISABLE = 0x9140;
// Always-on mirrors: readable without forcewake and without waking the GT.
constexpr uint32_t RPSTAT1 = 0x1381B4, PERF_LIMIT_REASONS = 0x1381A8, GT_CORE_STATUS = 0x138060,
	GT_GFX_RC6 = 0x138108, RP_STATE_CAP = 0x145998, FREQ_INFO_REC = 0x145EF0;

// RP_CONTROL and RP_IDLE_HYSTERSIS are never written. i915 writes 0x592 and 0xA once,
// but they only steer the threshold evaluation, which the timer path does not use. On
// the 9A49 host they read 0x400 and 0 under macOS, and RP_CONTROL reads 0x400 under
// i915 too while RPNSWREQ sets the clock. Their values are sampled and changes counted.
// Package power limit (MCHBAR mirror, and the MSR copies): read only.
constexpr uint32_t PACKAGE_POWER_SKU = 0x145930, PACKAGE_POWER_SKU_UNIT = 0x145938, PACKAGE_RAPL_LIMIT = 0x1459A0,
	VR_CURRENT_CONFIG = 0x1459B0; // PL4, the peak limit (WhateverXe #292 names both copies)
constexpr uint32_t MSR_RAPL_POWER_UNIT = 0x606, MSR_PKG_POWER_LIMIT = 0x610, MSR_VR_CURRENT_CONFIG = 0x601;
constexpr uint32_t BusyMaxEI = 20;        // ms, BUSY_MAX_EI
constexpr uint32_t UpThreshold = 95, DownThreshold = 85; // %, intel_rps_init()
constexpr uint32_t FreqScaler = 3;        // GEN9_FREQ_SCALER: 50 MHz -> 16.67 MHz units
constexpr uint32_t Engines = 6;

constexpr uint32_t frequency(uint32_t val) { return val << 23; } // GEN9_FREQUENCY()
constexpr uint32_t requested(uint32_t reg) { return reg >> 23; }
constexpr uint32_t mhz(uint32_t val) { return (val * 50 + 1) / FreqScaler; }

// i915 intel_engine_execlists_stats: wall time with a context on the engine.
// Apple's CSB events give the same edges as intel_engine_context_in/out; only
// idle <-> active matters here, so nested contexts need no count.
struct Engine {
	uint64_t total {}, start {};
	bool active {};
	void in(uint64_t now) { if (!active) { active = true; start = now; } }
	void out(uint64_t now) { if (active) { active = false; if (now > start) total += now - start; } }
	uint64_t busy(uint64_t now) const { return total + (active && now > start ? now - start : 0); }
};

enum Mode : uint32_t { LowPower, Between, HighPower, NoMode = UINT32_MAX };

struct RPS {
	static constexpr uint32_t Unknown = 0xFF; // i915 stores last_freq = -1 in a u8
	uint32_t rp0 {}, rpe {}, min {}, max {}, minSoft {}, maxSoft {}, idle {};
	uint32_t cur {}, last {Unknown}, mode {NoMode};
	int32_t lastAdj {};
	uint64_t pmTimestamp {}, engineLast[Engines] {};
	uint32_t pmInterval {1}, busyPct {};
	bool enabled {}, active {};
	uint64_t ups {}, downs {}, parks {}, unparks {}, ticks {};

	// __gen6_rps_get_freq_caps() + gen6_rps_init() + intel_rps_init(). RPe comes
	// from FREQ_INFO_REC; i915 may refine it through the pcode mailbox, which is
	// Apple's here, so that step is left out.
	bool init(uint32_t stateCap, uint32_t freqInfo) {
		const uint32_t hi = stateCap & 0xFF, lo = (stateCap >> 16) & 0xFF;
		if (stateCap == UINT32_MAX || !lo || lo >= hi || hi * FreqScaler >= Unknown) return false;
		rp0 = max = hi * FreqScaler; min = lo * FreqScaler;
		uint32_t e = freqInfo == UINT32_MAX ? 0 : ((freqInfo >> 8) & 0xFF) * FreqScaler;
		rpe = e < min ? min : e > max ? max : e;
		minSoft = min; maxSoft = max; idle = min; cur = rpe;
		return true;
	}
	uint32_t clamp(uint32_t v) const { return v < minSoft ? minSoft : v > maxSoft ? maxSoft : v; }

	// rps_set(): true when RPNSWREQ has to be written with frequency(last).
	bool set(uint32_t val, bool update) {
		if (val == last) return false;
		if (update) thresholds(val);
		last = val;
		return true;
	}
	// intel_rps_set()
	bool setCur(uint32_t val) { const bool w = active && set(val, true); cur = val; return w; }

	// gen6_rps_set_thresholds(): only the mode. The mode selects evaluation
	// intervals for the threshold interrupts, which the timer path does not use;
	// the percentages are the same in every mode.
	void thresholds(uint32_t val) {
		uint32_t m = mode;
		switch (mode) {
			case LowPower: if (val > rpe + 1 && val > cur) m = Between; break;
			case Between:
				if (val <= rpe && val < cur) m = LowPower;
				else if (val >= rp0 && val > cur) m = HighPower;
				break;
			case HighPower: if (val < (rpe + rp0) >> 1 && val < cur) m = Between; break;
			default: break;
		}
		if (val <= minSoft) m = LowPower;
		if (val >= maxSoft) m = HighPower;
		mode = m;
	}
	// gen9_rps_enable() -> rps_reset(). Returns true: always write min.
	bool enable() {
		mode = NoMode; last = Unknown; lastAdj = 0;
		const bool w = set(min, true);
		cur = min; enabled = true;
		return w;
	}
	// sysfs rps_max_freq_mhz semantics, fed by Apple's own frequency cap.
	bool limit(uint32_t top) {
		if (top < min) top = min;
		if (top > max) top = max;
		if (top == maxSoft) return false;
		maxSoft = top;
		return enabled && setCur(clamp(cur));
	}
	// intel_rps_unpark() + rps_start_timer(). pmTimestamp holds the elapsed part
	// of the interrupted sampling window while parked, as in i915.
	bool unpark(uint64_t now) {
		if (!enabled || active) return false;
		active = true; ++unparks;
		const bool w = setCur(clamp(cur));
		pmTimestamp = now - pmTimestamp; pmInterval = 1;
		return w;
	}
	// intel_rps_park() + rps_stop_timer(). True: write frequency(last).
	bool park(uint64_t now) {
		if (!enabled || !active) return false;
		active = false; ++parks;
		pmTimestamp = now - pmTimestamp;
		if (last <= idle) return false;
		set(idle, false);
		int32_t adj = lastAdj;
		adj = adj < 0 ? adj * 2 : -2;
		lastAdj = adj;
		const int32_t c = static_cast<int32_t>(cur) + adj;
		cur = c < static_cast<int32_t>(min) ? min : static_cast<uint32_t>(c);
		if (cur < rpe) { cur = rpe; lastAdj = 0; }
		return true;
	}
	// rps_timer() with rps_work() run at once. interval = ms until the next call.
	bool timer(const uint64_t (&busyNow)[Engines], uint64_t now, uint32_t &interval) {
		uint64_t top[3] {};
		for (uint32_t e = 0; e < Engines; ++e) {
			uint64_t busy = busyNow[e] > engineLast[e] ? busyNow[e] - engineLast[e] : 0;
			engineLast[e] = busyNow[e];
			for (auto &slot : top) if (busy > slot) { const uint64_t t = slot; slot = busy; busy = t; }
		}
		const uint64_t dt = now > pmTimestamp ? now - pmTimestamp : 0;
		pmTimestamp = now; interval = 0;
		if (!enabled || !active) return false;
		++ticks;
		uint64_t busy = top[0];
		for (uint32_t i = 1; i < 3 && top[i]; ++i) busy += top[i] >> i;
		busyPct = dt ? static_cast<uint32_t>(100 * busy / dt) : 0;
		bool write = false;
		if (100 * busy > UpThreshold * dt && cur < maxSoft) { pmInterval = 1; write = work(true); }
		else if (100 * busy < DownThreshold * dt && cur > minSoft) { pmInterval = 1; write = work(false); }
		else lastAdj = 0;
		interval = pmInterval;
		pmInterval = pmInterval * 2 < BusyMaxEI ? pmInterval * 2 : BusyMaxEI;
		return write;
	}
	// rps_work() for UP_THRESHOLD / DOWN_THRESHOLD. Without client boost: Apple
	// gives no counterpart of i915_request_wait().
	bool work(bool up) {
		int32_t adj = lastAdj;
		if (up) { adj = adj > 0 ? adj * 2 : 1; if (cur >= maxSoft) adj = 0; }
		else { adj = adj < 0 ? adj * 2 : -1; if (cur <= minSoft) adj = 0; }
		const int32_t f = static_cast<int32_t>(cur) + adj;
		const uint32_t val = clamp(f < 0 ? 0 : static_cast<uint32_t>(f));
		if (val > cur) ++ups; else if (val < cur) ++downs;
		const bool w = setCur(val);
		lastAdj = adj;
		return w;
	}
};

// #292 / gen11_rc6_enable(), media half only. Render power gating (bit 0) broke
// the render engine on RPL and is never part of the mask.
constexpr uint32_t RenderPG = 1U << 0, MediaPG = 1U << 1, MediaSamplerPG = 1U << 2, MediaHysteresis = 0x19;
constexpr uint32_t vdnPG(uint32_t n) { return (1U << (3 + 2 * n)) | (1U << (4 + 2 * n)); } // VDN_HCP | VDN_MFX
// Enabled video engines from the disable fuse; TGL has VCS0 and VCS2. 0 = do not touch.
constexpr uint32_t vcsFromFuse(uint32_t fuse) { return !fuse || fuse == UINT32_MAX ? 0 : ~fuse & 5U; }
constexpr uint32_t mediaMask(uint32_t vcs) {
	return !vcs ? 0 : MediaPG | MediaSamplerPG | (vcs & 1 ? vdnPG(0) : 0) | (vcs & 4 ? vdnPG(2) : 0);
}
static_assert(mediaMask(5) == 0x19E && !(mediaMask(5) & RenderPG), "media mask");
// Reading an MSR that a CPU lacks is a kernel panic. Linux intel_rapl_msr.c lists the
// PL4 MSR for TIGERLAKE_L (06_8C) but not for the H series (06_8D). a = CPUID.1:EAX.
constexpr bool peakLimitMSR(uint32_t a) { return ((a >> 8) & 0xF) == 6 && (((a >> 12) & 0xF0) | ((a >> 4) & 0xF)) == 0x8C; }
enum PGSkip : uint32_t { PGNone, PGFuse, PGFuseUnstable, PGRegister, PGReadback };

// Order of the WEXGTClock registry value (uint64_t each). tools/gtclk.swift decodes it.
enum Slot : uint32_t {
	Schema, Flags, Now, Samples, FWOk, RegA008, RegA00C, RegA024, RegRPSTAT, RegLimit, RegA210, RegA0C4, RegA0C8,
	RegFuse, RegA090, RegA094, RegRC6, RegCore, RegA070, RegA168, RegStateCap, RegFreqInfo,
	CurFreq, LastFreq, ReqMHz, Active, LastAdj, Interval, Ups, Downs, Parks, Unparks, Ticks, MaxReqMHz, BusyPct, PowerMode,
	Min, RPe, Max, SoftMax, Foreign, ForeignLast, ControlChanges, Enables, ResetsSeen, WakesSeen,
	PGMask, PGBefore, PGAfter, PGWrites, PGReadbackOk, PGLost, PGSkipReason, HystBefore, HystAfter, MaxActMHz,
	BusyRCS, Answers, SampleNs, Stale, ParkReadbackBad,
	RaplUnit, RaplSku, RaplLimit, MSRRaplUnit, MSRRaplLimit, PeakLimit, MSRPeakLimit, Slots // schema 3
};
// Decision log of DEBUG builds (WEXGTClockLog): 24-byte records, newest overwrite oldest.
enum LogKind : uint16_t { LogEnable = 1, LogUnpark, LogPark, LogUp, LogDown, LogHold, LogLimit, LogForeign, LogStale, LogControl, LogPG, LogReset, LogWake, LogSample };
struct LogRecord { uint64_t ns; uint16_t kind, cur; uint32_t a, b, c; };
static_assert(sizeof(LogRecord) == 24, "log record layout");
}
#endif
