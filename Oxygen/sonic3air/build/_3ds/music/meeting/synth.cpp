// A Genesis in small: six channels of 4-operator FM (the sixth one plays 8-bit drums), three square waves and noise.
// All instruments and drums are made here, nothing's sampled. Reads events from stdin: see song.py
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#include <iostream>
#include <sstream>
using namespace std;
static const double SR = 53267.0, PI = 3.14159265358979;
struct Op { double mul, tl, ar, d1, sl, d2, rr, det; };		// Multiple, level (0.75 dB steps), attack s, dB/s, dB, dB/s, dB/s, cents
struct Inst { int alg, fb; Op op[4]; double vib, vibDelay; };
static map<string, Inst> INST = {
	// op1..op4; carriers depend on the algorithm
	{ "bass",	{ 4, 5, { { 1, 18, .001, 55, 24, 14, 200, 0 }, { 1, 2, .001, 16, 12, 10, 260, 0 }, { 3, 25, .001, 110, 40, 30, 200, 0 }, { 1, 8, .001, 26, 20, 16, 260, 3 } }, 0, 0 } },
	{ "sub",	{ 4, 3, { { 1, 34, .001, 20, 20, 8, 200, 0 }, { 1, 0, .002, 5, 10, 5, 160, 0 }, { 2, 44, .001, 60, 40, 30, 200, 0 }, { 1, 14, .001, 30, 30, 20, 200, 0 } }, 0, 0 } },
	{ "epiano",	{ 4, 2, { { 14, 43, .001, 80, 36, 30, 90, 0 }, { 1, 9, .002, 16, 24, 9, 70, 0 }, { 1, 35, .001, 22, 22, 12, 70, 0 }, { 1, 5, .002, 13, 20, 8, 70, 4 } }, 0, 0 } },
	{ "vibes",	{ 4, 1, { { 4, 32, .001, 40, 22, 20, 60, 0 }, { 1, 3, .001, 14, 20, 10, 40, 0 }, { 10, 41, .001, 100, 40, 40, 60, 0 }, { 1, 12, .001, 20, 20, 14, 40, 5 } }, 0, 0 } },
	{ "flute",	{ 4, 3, { { 2, 37, .03, 4, 4, 1, 60, 0 }, { 1, 3, .035, 6, 3, 1, 70, 0 }, { 1, 46, .02, 10, 8, 2, 60, 0 }, { 2, 24, .05, 10, 6, 2, 70, 3 } }, 9, .22 } },
	{ "brass",	{ 4, 4, { { 1, 26, .055, 18, 7, 3, 80, 0 }, { 1, 4, .02, 6, 3, 1, 110, -3 }, { 1, 29, .07, 14, 6, 3, 80, 0 }, { 1, 5, .025, 6, 3, 1, 110, 5 } }, 7, .28 } },
	{ "guitar",	{ 4, 5, { { 3, 32, .001, 14, 12, 5, 80, 0 }, { 1, 4, .002, 7, 8, 4, 130, -3 }, { 1, 27, .001, 12, 10, 5, 80, 0 }, { 1, 5, .002, 7, 8, 4, 130, 4 } }, 10, .20 } },
	{ "reed",	{ 4, 1, { { 2, 28, .02, 10, 5, 2, 90, 0 }, { 1, 3, .015, 5, 3, 1, 120, 0 }, { 4, 46, .02, 20, 10, 4, 90, 0 }, { 1, 12, .015, 6, 4, 1, 120, 4 } }, 8, .26 } },
	{ "organ",	{ 4, 2, { { 1, 32, .01, 6, 4, 0, 90, 0 }, { 1, 5, .012, 4, 3, 0, 120, -4 }, { 3, 42, .01, 10, 6, 0, 90, 0 }, { 2, 14, .012, 4, 3, 0, 120, 4 } }, 11, .12 } },
	{ "strings",{ 4, 3, { { 1, 33, .12, 4, 3, 0, 40, 0 }, { 1, 6, .14, 3, 2, 0, 34, -7 }, { 1, 35, .16, 4, 3, 0, 40, 0 }, { 1, 6, .15, 3, 2, 0, 34, 7 } }, 5, .3 } },
};
static double hz(double n) { return 440.0 * pow(2.0, (n - 69.0) / 12.0); }
struct Env	// In dB below full, like the real one: it falls in straight lines, and rises quickly at first
{
	static double at(const Op& o, double t, double gate)
	{
		auto held = [&](double x) {
			if (x < o.ar) return 48.0 * pow(1.0 - x / o.ar, 3.0);
			x -= o.ar; const double first = o.d1 * x;
			return (first < o.sl) ? first : (o.sl + (x - o.sl / o.d1) * o.d2);
		};
		return (t < gate) ? held(t) : held(gate) + (t - gate) * o.rr;
	}
};
struct Out { vector<double> l, r; };
static double SINE[1025];
static inline double wave(double cycles) { cycles -= floor(cycles); return SINE[(int)(cycles * 1024)]; }		// 1024 steps, as in the chip
static double quant(double v, double steps) { return round(v * steps) / steps; }
static void fm(Out& out, const Inst& in, double start, double gate, double note, double vol, int pan, double slide)
{
	const long from = lround(start * SR);
	double ph[4] = { 0 }, fb1 = 0, fb2 = 0, env[4] = { 0 }, add[4] = { 0 }, det[4]; for (int i = 0; i < 4; ++i) det[i] = pow(2.0, in.op[i].det / 1200);
	const double fbk = in.fb ? 2.0 * pow(2.0, in.fb - 7) * .5 : 0;
	for (long k = 0;; ++k)
	{
		const double t = k / SR;
		if ((k & 15) == 0)
		{
			bool alive = false;
			for (int i = 0; i < 4; ++i) { const double d = Env::at(in.op[i], t, gate) + in.op[i].tl * .75; env[i] = d > 90 ? 0 : pow(10, -d / 20); if ((i & 1) && d < 70) alive = true; }
			if (!alive && t > gate) break;
			if (t > gate + 3) break;
		}
		double n = note;
		if ((k & 15) == 0 && slide != 0 && t < .06) n += slide * (1 - t / .06);
		if ((k & 15) == 0 && in.vib > 0 && t > in.vibDelay) n += in.vib / 100 * min(1.0, (t - in.vibDelay) * 4) * sin(2 * PI * 5.6 * t);
		if ((k & 15) == 0) { const double f = hz(n); for (int i = 0; i < 4; ++i) add[i] = f * in.op[i].mul * det[i] / SR; }
		for (int i = 0; i < 4; ++i) { ph[i] += add[i]; ph[i] -= floor(ph[i]); }
		auto op = [&](int i, double mod) { return wave(ph[i] + mod) * env[i]; };
		const double M = 4;
		const double a = op(0, (fb1 + fb2) * fbk); fb2 = fb1; fb1 = a;
		double v = 0;
		if (in.alg == 4) v = op(1, a * M) + op(3, op(2, 0) * M);
		else if (in.alg == 5) v = (op(1, a * M) + op(2, a * M) + op(3, a * M)) * .7;
		v = quant(v * .5 * vol, 256);			// 9 bits come out of it
		const size_t at = from + k;
		if (at >= out.l.size()) { out.l.resize(at + 65536, 0); out.r.resize(at + 65536, 0); }
		if (pan <= 0) out.l[at] += v;
		if (pan >= 0) out.r[at] += v;
	}
}
static void psg(Out& out, double start, double gate, double note, double vol, double decay, double attack)
{
	// Square, 16 volumes of 2 dB each, changed 60 times a second
	const long from = lround(start * SR); double ph = 0;
	const double period = round(3579545.0 / 32 / hz(note)), f = 3579545.0 / 32 / period;
	for (long k = 0; k / SR < gate + .12; ++k)
	{
		const double t = floor(k / SR * 60) / 60;
		double db = -20 * log10(max(vol, 1e-4)) + t * decay + (t < attack ? (1 - t / attack) * 20 : 0) + (k / SR > gate ? (t - gate) * 200 : 0);
		db = round(db / 2) * 2; if (db >= 34) { if (t > attack) break; continue; }
		ph += f / SR; ph -= floor(ph);
		const double v = (ph < .5 ? 1 : -1) * pow(10, -db / 20) * .16;
		const size_t at = from + k; if (at >= out.l.size()) { out.l.resize(at + 65536, 0); out.r.resize(at + 65536, 0); }
		out.l[at] += v; out.r[at] += v;
	}
}
static void noise(Out& out, double start, double vol, double decay, double rate)
{
	const long from = lround(start * SR); unsigned lfsr = 0x8000; double ph = 0; double v = 0;
	for (long k = 0; k / SR < .5; ++k)
	{
		const double t = floor(k / SR * 60) / 60; double db = -20 * log10(max(vol, 1e-4)) + t * decay; db = round(db / 2) * 2; if (db >= 34) break;
		ph += rate / SR; while (ph >= 1) { ph -= 1; const unsigned bit = (lfsr ^ (lfsr >> 3)) & 1; lfsr = (lfsr >> 1) | (bit << 15); v = (lfsr & 1) ? 1 : -1; }
		const size_t at = from + k; if (at >= out.l.size()) { out.l.resize(at + 65536, 0); out.r.resize(at + 65536, 0); }
		out.l[at] += v * pow(10, -db / 20) * .30; out.r[at] += v * pow(10, -db / 20) * .30;
	}
}
static double rnd() { static unsigned s = 12345; s = s * 1103515245u + 12345u; return ((s >> 16) & 0x7fff) / 16384.0 - 1; }
static vector<double> drum(const string& kind)
{
	// 16 kHz, 8 bits, like what fits into the cartridge
	const double R = 16000; vector<double> d((size_t)(R * .6)); double ph = 0, lp = 0, hp = 0;
	for (size_t k = 0; k < d.size(); ++k)
	{
		const double t = k / R; double v = 0, n = rnd(); lp += (n - lp) * .5; hp = n - lp;
		if (kind == "kick") { ph += (48 + 150 * exp(-t * 34)) / R; v = sin(2 * PI * ph) * exp(-t * 11) * 1.25 + n * exp(-t * 260) * .5; }
		else if (kind == "snare") { ph += (178 + 70 * exp(-t * 40)) / R; v = sin(2 * PI * ph) * exp(-t * 26) * .7 + (lp * .7 + hp * .6) * exp(-t * 15) * .95; }
		else if (kind == "rim") { ph += 1720 / R; v = (sin(2 * PI * ph) * .7 + sin(2 * PI * ph * .43) * .6) * exp(-t * 110) + hp * exp(-t * 300) * .6; }
		else if (kind == "snap") { const double e = exp(-t * 60) + .9 * (t > .011 ? exp(-(t - .011) * 75) : 0) + .9 * (t > .021 ? exp(-(t - .021) * 38) : 0); ph += 2300 / R; v = (hp * .75 + sin(2 * PI * ph) * .28) * e; }
		else if (kind == "tom1" || kind == "tom2" || kind == "tom3") { const double b = kind == "tom1" ? 190 : kind == "tom2" ? 142 : 104; ph += (b + b * .7 * exp(-t * 22)) / R; v = sin(2 * PI * ph) * exp(-t * 9.5) * 1.1 + lp * exp(-t * 60) * .45; }
		else if (kind == "block") { ph += 880 / R; v = (sin(2 * PI * ph) + .4 * sin(2 * PI * ph * 1.51)) * exp(-t * 62); }
		else if (kind == "clap") { const double e = exp(-t * 120) + (t > .010 ? exp(-(t - .010) * 120) : 0) + (t > .020 ? exp(-(t - .020) * 26) : 0); v = (lp * .45 + hp * .8) * e; }
		else if (kind == "boom") { ph += (42 + 120 * exp(-t * 26)) / R; v = sin(2 * PI * ph) * exp(-t * 6) * 1.35 + n * exp(-t * 300) * .4; }
		else if (kind == "crash") { v = (hp * .9 + lp * .2) * (exp(-t * 6.5)) * .8; }
		d[k] = round(max(-1.0, min(1.0, v)) * 127) / 127;
	}
	return d;
}
int main(int c, char** v)
{
	for (int i = 0; i < 1025; ++i) SINE[i] = sin(2 * PI * (i + .5) / 1024);
	const double loop = atof(v[2]); Out o; o.l.resize((size_t)(loop * SR * 2.2)); o.r = o.l; map<string, vector<double>> kits; vector<pair<double, pair<string, double>>> dac;
	string line;
	while (getline(cin, line))
	{
		istringstream s(line); string k; s >> k;
		if (k == "fm") { string i; double a, g, n, vol, sl; int p; s >> i >> a >> g >> n >> vol >> p >> sl; fm(o, INST.at(i), a, g, n, vol, p, sl); }
		else if (k == "psg") { double a, g, n, vol, d, at; s >> a >> g >> n >> vol >> d >> at; psg(o, a, g, n, vol, d, at); }
		else if (k == "noise") { double a, vol, d, r; s >> a >> vol >> d >> r; noise(o, a, vol, d, r); }
		else if (k == "dac") { string n; double a, vol; s >> n >> a >> vol; dac.push_back({ a, { n, vol } }); }
	}
	for (size_t i = 0; i < dac.size(); ++i)		// One at a time: the next one cuts it off
	{
		auto& d = kits[dac[i].second.first]; if (d.empty()) d = drum(dac[i].second.first);
		const double until = i + 1 < dac.size() ? dac[i + 1].first : 1e9; const size_t from = (size_t)lround(dac[i].first * SR);
		for (size_t k = 0;; ++k) { const double t = k / SR; const size_t at = (size_t)(t * 16000); if (at >= d.size() || dac[i].first + t >= until) break; const double x = d[at] * dac[i].second.second * .72; if (from + k < o.l.size()) { o.l[from + k] += x; o.r[from + k] += x; } }
	}
	// The second time around, so that everything that still rings at the end is there at the beginning. And the soft filter of a model 1
	const size_t n = (size_t)lround(loop * SR); vector<float> w(n * 2); double lp[2] = { 0, 0 }, lp2[2] = { 0, 0 }, dc[2] = { 0, 0 }; const double a = 1 - exp(-2 * PI * 12500 / SR), h = 1 - exp(-2 * PI * 22 / SR);
	for (size_t k = 0; k < n * 2; ++k) for (int s = 0; s < 2; ++s)
	{
		double x = (s ? o.r : o.l)[k]; lp[s] += (x - lp[s]) * a; lp2[s] += (lp[s] - lp2[s]) * a * 1.4; dc[s] += (lp2[s] - dc[s]) * h; if (k >= n) w[(k - n) * 2 + s] = (float)(lp2[s] - dc[s]);
	}
	FILE* f = fopen(v[1], "wb"); fwrite(w.data(), 4, w.size(), f); fclose(f);
}
