/*
  ZynAddSubFX - a software synthesizer

  Overlay.cpp - What the port metadata does not say

  This program is free software; you can redistribute it and/or
  modify it under the terms of the GNU General Public License
  as published by the Free Software Foundation; either version 2
  of the License, or (at your option) any later version.
*/
#include "Overlay.h"
#include "PortModel.h"

#include <cctype>
#include <cmath>
#include <cwctype>
#include <cstring>
#include <map>
#include <set>

namespace zynui {
namespace overlay {

bool hiddenGroup(const std::string &base)
{
    static const std::set<std::string> hidden = {
        "bank",       //the bank browser has its own dialog
        "presets",    //copy and paste of presets: Edit menu
        "io",         //audio and MIDI devices: Options dialog
        "automate",   //MIDI learn: its own dialog
        "watch",      //engine internals
        "HDDRecorder",
        "Pmidi",
        "self",
        "parameter",
    };
    return hidden.count(base) != 0;
}

std::wstring groupLabel(const std::string &base, const char *doc)
{
    static const std::map<std::string, std::wstring> names = {
        {"part",            L"Part"},
        {"kit",             L"Kit item"},
        {"adpars",          L"AddSynth"},
        {"subpars",         L"SubSynth"},
        {"padpars",         L"PADsynth"},
        {"GlobalPar",       L"Global"},
        {"VoicePar",        L"Voice"},
        {"AmpEnvelope",     L"Amplitude envelope"},
        {"FreqEnvelope",    L"Frequency envelope"},
        {"FilterEnvelope",  L"Filter envelope"},
        {"BandWidthEnvelope", L"Bandwidth envelope"},
        {"FMAmpEnvelope",   L"Modulator amplitude envelope"},
        {"FMFreqEnvelope",  L"Modulator frequency envelope"},
        {"AmpLfo",          L"Amplitude LFO"},
        {"FreqLfo",         L"Frequency LFO"},
        {"FilterLfo",       L"Filter LFO"},
        {"GlobalFilter",    L"Filter"},
        {"VoiceFilter",     L"Filter"},
        {"filterpars",      L"Filter"},
        {"OscilSmp",        L"Oscillator"},
        {"FMSmp",           L"Modulator oscillator"},
        {"oscilgen",        L"Oscillator"},
        {"Reson",           L"Resonance"},
        {"resonance",       L"Resonance"},
        {"sysefx",          L"System effect"},
        {"insefx",          L"Insertion effect"},
        {"partefx",         L"Part effect"},
        {"microtonal",      L"Tuning"},
        {"ctl",             L"Controllers"},
        {"config",          L"Settings"},
        {"Alienwah",        L"AlienWah"},
        {"DynamicFilter",   L"Dynamic filter"},
        {"filter",          L"Band"},
        {"freqcrossover",   L"Crossover"},
        {"Pvowels",         L"Vowel"},
        {"Pformants",       L"Formant"},
        {"Psysefxvol",      L"Sends to system effect"},
        {"sysefxfrom",      L"Routing from system effect"},
        {"Psysefxsend",     L"Sends from system effect"},
    };
    auto it = names.find(base);
    if(it != names.end())
        return it->second;
    if(doc && *doc && strlen(doc) <= 32 && !strchr(doc, '\n'))
        return widen(doc);
    return widen(base);
}

//! The first line of a description, trimmed, without a final full stop
static std::string firstLine(const std::string &doc)
{
    std::string s = doc.substr(0, doc.find('\n'));
    while(!s.empty() && isspace((unsigned char)s.back()))
        s.pop_back();
    size_t b = 0;
    while(b < s.size() && isspace((unsigned char)s[b]))
        ++b;
    s = s.substr(b);
    if(!s.empty() && s.back() == '.')
        s.pop_back();
    return s;
}

std::wstring paramLabel(const std::string &nodePath, const std::string &base,
                        const std::string &doc, const std::string &shortName)
{
    //the engine describes a voice's volume as "Part Volume"
    if(base == "volume" && nodePath.find("/VoicePar") != std::string::npos)
        return L"Voice volume";
    //names the descriptions do not give well
    static const std::map<std::string, std::wstring> names = {
        {"efftype",  L"Effect type"},
        {"preset",   L"Effect preset"},
        {"Pkeyshift", L"Key shift"},
        {"magnitude", L"Harmonic magnitude"},
        {"phase",     L"Harmonic phase"},
        {"Penvval",   L"Point value"},
        {"Penvdt",    L"Point time"},
        {"envdt",     L"Point time"},
        {"Prespoints", L"Resonance point"},
        {"Pmapping",  L"Mapped scale degree"},
        {"Pinsparts", L"Where the insertion effect works"},
        {"VoicePar",  L"Voice enabled"},
        {"Hrandgrouping", L"Same randomness for all voices"},
        {"Prand",     L"Phase randomness"},
        {"Pfilterbeforews", L"Filter before waveshaping"},
        {"PVolumeminus", L"Invert the voice (signal inverter)"},
        {"Pscaleshift", L"Scale shift"},
        {"cfg.OscilSize", L"Size Of Oscillator Wavetable"},
        {"cfg.OscilPower", L"Size Of Oscillator Wavetable, as a power of two"},
        {"portamento.proportional", L"Proportional portamento time"},
        {"PAfreq",    L"Frequency of the 'A' note"},
        {"Pefxroute", L"Part effect output"},
        {"Pefxbypass", L"Part effect bypassed"},
    };
    auto it = names.find(base);
    if(it != names.end())
        return it->second;

    std::string s = firstLine(doc);
    //"Panning of ADsynth (0 random, 1 left, 127 right)": the explanation
    //stays in the description
    size_t paren = s.find(" (");
    if(paren != std::string::npos && paren > 3 && s.back() == ')')
        s = s.substr(0, paren);
    if(s.empty() || s.size() > 60 || s == base)
        s = !shortName.empty() ? shortName : base;
    if(!s.empty())
        s[0] = (char)toupper((unsigned char)s[0]);
    return widen(s);
}

//! Time parameters the engine keeps in seconds without saying so
static void addUnits(Param &p)
{
    if(!p.unit.empty() || p.type != 'f')
        return;
    const std::string &n = p.name;
    if(n == "A_dt" || n == "D_dt" || n == "R_dt" || n == "delay" ||
       n == "fadein" || n == "fadeout")
        p.unit = "S";
    if(n == "envdt")
        p.unit = "ms";
    if(n == "PAfreq")
        p.unit = "Hz";
}

void arrange(const std::string &, std::vector<Param> &params)
{
    for(Param &p : params)
        addUnits(p);

    //The engine keeps old integer ports beside their newer float ones
    //(Pvolume and Volume, PA_dt and A_dt ...), with the same description.
    //Show the float one, which has the unit.
    std::map<std::wstring, int> floats, count;
    for(const Param &p : params) {
        ++count[p.label];
        if(p.type == 'f')
            ++floats[p.label];
    }
    std::vector<Param> kept;
    for(Param &p : params) {
        if(count[p.label] > 1 && floats[p.label] > 0 && p.type != 'f')
            continue;
        //EffectMgr's "parameter#128": numbered aliases of the effect's own
        //named settings, which the effect type's group shows
        if(p.name == "parameter" && p.count > 0)
            continue;
        //the envelope's point times twice: Penvdt (0 to 127) and envdt
        //(milliseconds); the one in milliseconds is kept
        if(p.name == "Penvdt")
            continue;
        kept.push_back(p);
    }
    //Still the same name: different parameters with one description
    std::map<std::wstring, int> seen;
    for(const Param &p : kept)
        ++seen[p.label];
    for(Param &p : kept)
        if(seen[p.label] > 1) {
            //"... parameter 1", "... parameter 2" when the ports are
            //numbered (Pfilterpar1, Phrpos.par2), else the port's name
            size_t d = p.name.size();
            while(d > 0 && isdigit((unsigned char)p.name[d - 1]))
                --d;
            p.label += d < p.name.size()
                           ? L" " + widen(p.name.substr(d))
                           : L" (" + widen(p.name) + L")";
        }
    params.swap(kept);
}

std::wstring arrayIndexName(const std::string &base)
{
    if(base == "magnitude" || base == "phase")
        return L"Harmonic";
    if(base == "Penvval" || base == "Penvdt" || base == "envval" ||
       base == "envdt" || base == "Prespoints")
        return L"Point";
    if(base == "Pmapping")
        return L"Key";
    if(base == "Pinsparts")
        return L"Insertion effect";
    if(base == "Pefxroute" || base == "Pefxbypass")
        return L"Part effect";
    if(base == "Phmag" || base == "Phrelbw")
        return L"Harmonic";
    if(base == "vowel_seq")
        return L"Step";
    if(base == "part")
        return L"Part";
    if(base == "VoicePar")
        return L"Voice";
    if(base == "to")
        return L"System effect";
    return L"Item";
}

//! The last segment of a node path: "/part0/kit0/adpars/" -> "adpars"
static std::string lastSegment(const std::string &path)
{
    std::string p = path;
    if(!p.empty() && p.back() == '/')
        p.pop_back();
    size_t s = p.rfind('/');
    std::string seg = s == std::string::npos ? p : p.substr(s + 1);
    while(!seg.empty() && isdigit((unsigned char)seg.back()))
        seg.pop_back(); //"part0" -> "part"
    return seg;
}

static Param action(const std::string &nodePath, const char *port,
                    const wchar_t *label, const wchar_t *doc, int arg = -1)
{
    Param a;
    a.name      = port;
    a.path      = nodePath + port;
    a.label     = label;
    a.doc       = doc;
    a.action    = true;
    a.actionArg = arg;
    return a;
}

void addExtras(const Node &n, std::vector<Param> &params)
{
    const std::string seg = lastSegment(n.path);
    if(n.path == "/")
        params.push_back(action("/", "Panic", L"Stop all sound",
                                L"Silences every note at once"));
    if(seg == "part" && n.path.find('/', 1) == n.path.size() - 1) {
        params.push_back(action(n.path, "captureMin",
            L"Lowest key: take the last note played",
            L"Sets the lowest key of the part to the last note played"));
        params.push_back(action(n.path, "captureMax",
            L"Highest key: take the last note played",
            L"Sets the highest key of the part to the last note played"));
    }
    if(seg == "OscilSmp" || seg == "FMSmp" || seg == "oscilgen") {
        params.push_back(action(n.path, "convert2sine",
            L"Convert to sine harmonics",
            L"Turns the current waveform into its harmonics on a sine base "
            L"function"));
        params.push_back(action(n.path, "use-as-base",
            L"Use as base function",
            L"Makes the current waveform the base function"));
    }
    if(seg.size() > 8 && seg.compare(seg.size() - 8, 8, "Envelope") == 0) {
        //free mode's points: the engine's own add and delete, at the point
        //chosen with the point number
        Param a = action(n.path, "addPoint",
            L"Add a point after the chosen point",
            L"Inserts a copy of the point chosen with the point number right "
            L"after it, and switches the envelope to free mode");
        a.indexFrom = "Penvval";
        params.push_back(a);
        Param d = action(n.path, "delPoint", L"Delete the chosen point",
            L"Deletes the point chosen with the point number, and switches "
            L"the envelope to free mode. The first and the last point stay, "
            L"and an envelope keeps at least 3 points");
        d.indexFrom = "Penvval";
        params.push_back(d);
    }
    if(seg == "padpars")
        params.push_back(action(n.path, "prepare",
            L"Apply changes (rebuild the PADsynth samples)",
            L"PADsynth settings take effect when its samples are rebuilt"));
    if(seg == "Reson" || seg == "resonance") {
        params.push_back(action(n.path, "smooth", L"Smooth the response",
                                L"Smooths out the frequency response"));
        params.push_back(action(n.path, "interpolatepeaks",
            L"Interpolate between peaks",
            L"Generates the response from its peak values", 0));
        params.push_back(action(n.path, "randomize", L"Randomize",
                                L"Randomizes the frequency response", 0));
        params.push_back(action(n.path, "zero", L"Reset the response",
                                L"Resets the frequency response to flat"));
    }
    if(seg == "microtonal") {
        Param t;
        t.name  = "tunings";
        t.path  = n.path + "tunings";
        t.type  = t.send = 's';
        t.multiline = true;
        t.label = L"Tunings, one step per line";
        t.doc   = L"Each line is one step of the scale: cents with a decimal "
                  L"point (like 100.0) or a ratio (like 3/2). The last line "
                  L"is the octave. Ctrl+Enter applies.";
        params.push_back(t);
        Param m = t;
        m.name  = "mapping";
        m.path  = n.path + "mapping";
        m.label = L"Key mapping, one key per line";
        m.doc   = L"Each line maps a key to a scale degree; x leaves the key "
                  L"silent. Used when mapping is enabled. Ctrl+Enter applies.";
        params.push_back(m);
    }
}

// ------------------------------------------------------------ sections

//! One section: its name and the settings it takes, as port names; a name
//! ending in '*' takes every port starting with it
struct SectionRule {
    const wchar_t *label;
    std::vector<const char *> ports;
};

static bool takes(const SectionRule &r, const std::string &name)
{
    for(const char *p : r.ports) {
        const size_t n = strlen(p);
        if(n && p[n - 1] == '*') {
            if(name.compare(0, n - 1, p, n - 1) == 0)
                return true;
        } else if(name == p)
            return true;
    }
    return false;
}

//! The rules for a group, chosen by the last part of its path
static const std::vector<SectionRule> *rulesFor(const std::string &nodePath)
{
    static const std::vector<SectionRule> padsynth = {
        {L"Output", {"PStereo", "PPanning", "PVolume", "Volume",
                     "PAmpVelocityScaleFunction", "Fadein_adjustment"}},
        {L"Punch", {"PPunch*"}},
        {L"Filter velocity", {"PFilterVelocity*"}},
        {L"Frequency", {"Pfixedfreq", "PfixedfreqET", "PBendAdjust",
                        "POffsetHz", "PDetune", "PCoarseDetune", "PDetuneType",
                        "octave", "coarsedetune"}},
        {L"Harmonic profile", {"Pmode", "Php.*"}},
        {L"Overtones", {"Phrpos.*"}},
        {L"Bandwidth", {"Pbandwidth", "Pbwscale"}},
        {L"Sample", {"Pquality.*", "prepare"}},
    };
    static const std::vector<SectionRule> addGlobal = {
        {L"Output", {"PStereo", "PPanning", "Volume", "PVolume",
                     "PAmpVelocityScaleFunction", "Fadein_adjustment",
                     "Hrandgrouping"}},
        {L"Punch", {"PPunch*"}},
        {L"Filter velocity", {"PFilterVelocity*"}},
        {L"Frequency", {"PDetune", "PCoarseDetune", "PDetuneType",
                        "PBandwidth", "octave", "coarsedetune"}},
    };
    static const std::vector<SectionRule> addVoice = {
        {L"Voice", {"Enabled", "Type", "PDelay", "Presonance", "PsyncEnabled"}},
        {L"Unison", {"Unison_*"}},
        {L"Modulator", {"PFM*", "FM*", "PextFMoscil", "PFMoscilphase"}},
        //not "Oscillator" or "Filter": the voice has groups of those names
        {L"Oscillator source", {"Pextoscil", "Poscilphase"}},
        {L"Frequency", {"Pfixedfreq", "PfixedfreqET", "PBendAdjust",
                        "POffsetHz", "PDetune", "PCoarseDetune", "PDetuneType",
                        "octave", "coarsedetune", "PFreqEnvelopeEnabled",
                        "PFreqLfoEnabled"}},
        {L"Amplitude", {"PPanning", "volume", "Volume", "PVolume",
                        "PVolumeminus", "PAAEnabled",
                        "PAmpVelocityScaleFunction", "PAmpEnvelopeEnabled",
                        "PAmpLfoEnabled"}},
        {L"Filter switches", {"PFilter*", "Pfilter*"}},
    };
    static const std::vector<SectionRule> subsynth = {
        {L"Output", {"Pstereo", "Volume", "PVolume", "PPanning",
                     "AmpVelocityScaleFunction", "PAmpVelocityScaleFunction"}},
        {L"Frequency", {"PDetune", "PCoarseDetune", "PDetuneType",
                        "Pfixedfreq", "PfixedfreqET", "PBendAdjust",
                        "POffsetHz", "octave", "coarsedetune",
                        "PFreqEnvelopeEnabled"}},
        {L"Filter switches", {"PGlobalFilter*"}},
        {L"Harmonics", {"Pnumstages", "Pbandwidth", "Phmagtype", "Phmag",
                        "Phrelbw", "Pbwscale", "Pstart",
                        "PBandWidthEnvelopeEnabled"}},
        {L"Overtones", {"POvertoneSpread.*"}},
    };
    static const std::vector<SectionRule> part = {
        {L"Part", {"Penabled", "Volume", "Pvolume", "Ppanning", "Pkeyshift",
                   "Prcvchn"}},
        {L"Keys and voices", {"Pkeylimit", "Pvoicelimit", "Pminkey",
                              "Pmaxkey", "Pnoteon", "Pvelsns", "Pveloffs",
                              "captureMin", "captureMax"}},
        {L"Modes", {"Pkitmode", "Pdrummode", "Ppolymode", "Plegatomode",
                    "polyType"}},
        {L"Instrument information", {"info.*", "Pname"}},
        {L"Effect routing", {"Pefxroute", "Pefxbypass"}},
    };
    static const std::vector<SectionRule> controllers = {
        {L"Pitch wheel", {"pitchwheel.*"}},
        {L"Modulation wheel", {"modwheel.*"}},
        {L"Portamento", {"portamento.*"}},
        {L"Controller depths", {"panning.*", "filtercutoff.*", "filterq.*",
                                "bandwidth.*", "resonancecenter.*",
                                "resonancebandwidth.*"}},
        {L"Controllers received", {"expression.receive", "fmamp.receive",
                                   "volume.receive", "sustain.receive",
                                   "NRPN.receive"}},
    };
    static const std::vector<SectionRule> oscillator = {
        {L"Base function", {"Pcurrentbasefunc", "Pbasefunc*", "use-as-base"}},
        {L"Harmonics", {"magnitude", "phase", "Phmagtype", "Pharmonicshift*",
                        "convert2sine"}},
        {L"Randomness", {"Prand", "Pamprand*"}},
        {L"Adaptive harmonics", {"Padaptiveharmonics*"}},
        {L"Waveshaping", {"Pwaveshaping*"}},
        {L"Filter", {"Pfilter*"}},
        {L"Spectrum adjust", {"Psatype", "Psapar"}},
        {L"Modulation", {"Pmodulation*"}},
    };
    static const std::vector<SectionRule> filter = {
        {L"Filter", {"Pcategory", "Ptype", "Pstages", "baseq", "basefreq",
                     "freqtracking", "gain", "type-*", "Pfreq", "Pq",
                     "Pfreqtrack", "Pgain"}},
        {L"Formants", {"Pnumformants", "Pformantslowness", "Pvowelclearness",
                       "Pcenterfreq", "Poctavesfreq"}},
        {L"Vowel sequence", {"Psequence*", "vowel_seq"}},
    };
    static const std::vector<SectionRule> settings = {
        {L"Audio", {"cfg.SampleRate", "cfg.SoundBufferSize", "cfg.OscilSize",
                    "cfg.OscilPower", "cfg.Interpolation", "cfg.SwapStereo",
                    "cfg.AudioOutputCompressor"}},
        {L"Files", {"cfg.GzipCompression", "cfg.SaveFullXml",
                    "cfg.CheckPADsynth"}},
    };
    static const std::vector<SectionRule> tuning = {
        {L"Scale", {"Penabled", "PAnote", "PAfreq", "Pscaleshift",
                    "Pinvertupdown", "Pinvertupdowncenter", "Pglobalfinedetune",
                    "Pname", "Pcomment", "tunings", "octavesize"}},
        {L"Keyboard mapping", {"Pfirstkey", "Plastkey", "Pmiddlenote",
                               "Pmapsize", "Pmappingenabled", "Pmapping",
                               "mapping"}},
    };

    std::string seg = nodePath;
    if(!seg.empty() && seg.back() == '/')
        seg.pop_back();
    seg = seg.substr(seg.rfind('/') + 1);
    std::string base = seg;
    while(!base.empty() && isdigit((unsigned char)base.back()))
        base.pop_back();

    if(base == "padpars")                      return &padsynth;
    if(base == "GlobalPar")                    return &addGlobal;
    if(base == "VoicePar")                     return &addVoice;
    if(base == "subpars")                      return &subsynth;
    if(base == "part" && nodePath.find('/', 1) == nodePath.size() - 1)
                                               return &part;
    if(base == "ctl")                          return &controllers;
    if(base == "OscilSmp" || base == "FMSmp" || base == "oscilgen")
                                               return &oscillator;
    if(base == "GlobalFilter" || base == "VoiceFilter" ||
       base == "filterpars")                   return &filter;
    if(base == "config")                       return &settings;
    if(base == "microtonal")                   return &tuning;
    return nullptr;
}

//! Larger groups than this get sections
constexpr size_t kSectionThreshold = 12;

std::vector<Section> sections(const std::string &nodePath,
                              const std::vector<Param> &params)
{
    std::vector<Section> out;
    const std::vector<SectionRule> *rules = rulesFor(nodePath);
    if(!rules || params.size() <= kSectionThreshold)
        return out;
    std::vector<Section> s(rules->size());
    Section other;
    other.label = L"Other";
    for(size_t i = 0; i < rules->size(); ++i)
        s[i].label = (*rules)[i].label;
    for(const Param &p : params) {
        bool placed = false;
        for(size_t i = 0; i < rules->size() && !placed; ++i)
            if(takes((*rules)[i], p.name)) {
                s[i].params.push_back(p);
                placed = true;
            }
        if(!placed)
            other.params.push_back(p);
    }
    for(Section &sec : s)
        if(!sec.params.empty())
            out.push_back(std::move(sec));
    if(!other.params.empty())
        out.push_back(std::move(other));
    if(out.size() < 2)
        out.clear(); //one section is no division
    return out;
}

static bool contains(const std::wstring &hay, const wchar_t *needle)
{
    std::wstring h = hay, n = needle;
    for(auto &c : h) c = (wchar_t)towlower(c);
    for(auto &c : n) c = (wchar_t)towlower(c);
    return h.find(n) != std::wstring::npos;
}

static std::wstring percent(double v)
{
    return std::to_wstring((long long)std::lround(v)) + L" %";
}

//! MIDI note number as a name: 60 is C4
static std::wstring noteName(int n)
{
    static const wchar_t *names[12] = {L"C", L"C sharp", L"D", L"D sharp",
        L"E", L"F", L"F sharp", L"G", L"G sharp", L"A", L"A sharp", L"B"};
    if(n < 0 || n > 127)
        return std::to_wstring(n);
    return std::wstring(names[n % 12]) + std::to_wstring(n / 12 - 1) +
           L" (" + std::to_wstring(n) + L")";
}

static std::wstring fmtw(const wchar_t *f, double v)
{
    wchar_t b[64];
    swprintf(b, 64, f, v);
    return b;
}

static std::wstring hz(double f)
{
    if(f >= 1000.0)
        return fmtw(L"%.2f kHz", f / 1000.0);
    return fmtw(f < 10 ? L"%.2f Hz" : L"%.0f Hz", f);
}

static std::wstring ms(double t)
{
    if(t >= 1000.0)
        return fmtw(L"%.2f s", t / 1000.0);
    return fmtw(t < 10 ? L"%.1f ms" : L"%.0f ms", t);
}

static std::wstring signedText(double v, const wchar_t *f)
{
    const std::wstring s = fmtw(f, std::fabs(v));
    if(s == fmtw(f, 0.0)) //rounds to nothing: no sign
        return s;
    return (v > 0 ? L"+" : L"-") + s;
}

//! 64 is the middle: "+12 %", "-50 %", "0 %, centre"
static std::wstring centredPercent(double v)
{
    const double d = (v - 64) * 100.0 / 64.0;
    return std::lround(d) == 0 ? L"0 %, centre" : signedText(d, L"%.0f %%");
}

//! A velocity sensing curve (VelF in Util.cpp): 127 ignores velocity, 64 is
//! linear, lower values are more sensitive
static std::wstring velocityCurve(int v)
{
    if(v >= 127)
        return L"off, velocity ignored";
    if(v == 64)
        return L"linear";
    const double x = std::pow(8.0, (64.0 - v) / 64.0);
    return fmtw(L"curve exponent %.2f", x) +
           (v < 64 ? L", more sensitive" : L", less sensitive");
}

//! A path's segment @p back levels above its last one, without numbers:
//! "/sysefx0/Echo/Pdelay": 1 is "Echo", 2 "sysefx"
static std::string segmentAbove(const std::string &path, int back)
{
    size_t end = path.size();
    for(int i = 0; i < back && end != std::string::npos; ++i) {
        end = path.rfind('/', end - 1);
        if(end == 0 || end == std::string::npos)
            return std::string();
    }
    const size_t start = path.rfind('/', end - 1);
    std::string s = path.substr(start + 1, end - start - 1);
    while(!s.empty() && isdigit((unsigned char)s.back()))
        s.pop_back();
    return s;
}

static bool endsWith(const std::string &s, const char *e)
{
    const size_t n = strlen(e);
    return s.size() >= n && s.compare(s.size() - n, n, e) == 0;
}

//! The engine's own meaning of a 0 to 127 setting that has no unit in its
//! metadata, from the code that uses it (src/Synth, src/Effects ...)
static std::wstring formatZyn(const Param &p, double v, int iv)
{
    const std::string &n = p.name;
    const std::string grp = segmentAbove(p.path, 1); //"AmpLfo", "Echo" ...
    const std::string grp2 = segmentAbove(p.path, 2);
    const double t = v / 127.0;
    auto pct = [&]() { return fmtw(L"%.0f %%", t * 100.0); };

    //velocity sensing curves
    if(endsWith(n, "VelocityScaleFunction") || n == "Pvelsns" ||
       n == "PPunchVelocitySensing")
        return velocityCurve(iv);

    //LFOs; their depth depends on what they move
    if(endsWith(grp, "Lfo")) {
        if(n == "Pintensity") {
            if(grp == "AmpLfo")
                return pct();
            if(grp == "FilterLfo")
                return fmtw(L"%.2f octaves", t * 4.0);
            return fmtw(L"%.0f cents", std::pow(2.0, t * 11.0) - 1.0);
        }
        if(n == "Pstartphase")
            return iv == 0 ? L"random"
                           : fmtw(L"%.0f degrees", (v - 64) * 360.0 / 127.0);
        if(n == "Pcutoff")
            return iv == 127 ? L"off" : hz((v + 7) * (v + 7) / 450.56);
        if(n == "Prandomness")
            return pct();
        if(n == "Pfreqrand")
            return iv == 0 ? L"off" : fmtw(L"up to %.2f octaves", t * t * 4.0);
        if(n == "Pstretch")
            return iv == 64 ? L"0 %, none" : centredPercent(v);
        if(n == "numerator" || n == "denominator")
            return iv == 0 ? L"0, tempo sync off" : std::to_wstring(iv);
    }

    //envelopes; their values depend on what they move
    if(endsWith(grp, "Envelope")) {
        if(n == "PA_dt" || n == "PD_dt" || n == "PR_dt")
            return ms((std::pow(2.0, t * 12.0) - 1.0) * 10.0);
        if(n == "Penvsustain")
            return iv == 0 ? L"none" : L"point " + std::to_wstring(iv + 1);
        if(n == "Penvstretch")
            return iv == 0 ? L"off" : fmtw(L"%.0f %%", v * 100.0 / 64.0);
        if(n == "PA_val" || n == "PD_val" || n == "PS_val" || n == "PR_val" ||
           n == "Penvval") {
            if(grp == "AmpEnvelope" || grp == "FMAmpEnvelope")
                return pct();
            if(grp == "FreqEnvelope" || grp == "FMFreqEnvelope") {
                double c = (std::pow(2.0, 6.0 * std::fabs(v - 64) / 64.0) - 1.0) *
                           100.0;
                return signedText(v < 64 ? -c : c, L"%.0f cents");
            }
            if(grp == "FilterEnvelope")
                return signedText((v - 64) * 6.0 / 64.0, L"%.2f octaves");
            if(grp == "BandWidthEnvelope")
                return fmtw(L"bandwidth times %.2f",
                            std::pow(2.0, (v - 64) * 10.0 / 64.0));
        }
    }

    //formant filters and their vowels
    if(n == "Pcenterfreq")
        return hz(10000.0 * std::pow(10.0, -2.0 * (1.0 - t)));
    if(n == "Poctavesfreq")
        return fmtw(L"%.2f octaves", 0.25 + 10.0 * t);
    if(grp == "Pformants") {
        if(n == "amp")
            return iv == 127 ? L"0 dB" : fmtw(L"%.1f dB", -80.0 * (1.0 - t));
        if(n == "q")
            return fmtw(L"Q times %.2f", std::pow(25.0, (v - 32) / 64.0));
        if(n == "freq")
            return pct();
    }
    if(n == "Pformantslowness" || n == "Pvowelclearness" ||
       n == "Psequencestretch")
        return pct();
    //the comb filter's (and the effects') cut-off filters
    if(n == "Phpf") {
        if(iv == 0)
            return L"off";
        const double base = grp == "Distortion" || grp == "Sympathetic"
                                ? 25000.0 : 10000.0;
        return hz(std::pow(base, std::sqrt(t)) + 20.0);
    }
    if(n == "Plpf")
        return iv == 127 ? L"off" : hz(std::pow(25000.0, std::sqrt(t)) + 40.0);

    //AddSynth, PADsynth, SubSynth
    if(n == "PPunchStrength")
        return iv == 0 ? L"off" : fmtw(L"+%.1f dB", 30.0 * t);
    if(n == "PPunchTime")
        return ms(std::pow(10.0, 3.0 * t) / 10.0);
    if(n == "PPunchStretch")
        return iv == 0 ? L"off" : fmtw(L"%.0f %%", v * 100.0 / 64.0);
    if(n == "PFilterVelocityScale" || n == "PGlobalFilterVelocityScale")
        return iv == 0 ? L"off" : fmtw(L"up to %.2f octaves", t * 6.0);
    if(n == "Fadein_adjustment")
        return iv == 0 ? L"no fade-in"
                       : fmtw(L"fade-in times %.2f", (v / 20.0) * (v / 20.0));
    if(n == "PfixedfreqET")
        return iv == 0 ? L"0, no key tracking"
                       : fmtw(L"key tracking %.0f %%",
                              (std::pow(2.0, (v - 1) / 63.0) - 1.0) *
                              (v > 64 ? std::log2(3.0) : 1.0) * 100.0);
    if(n == "PBendAdjust")
        return iv == 64 ? L"off"
                        : fmtw(L"pitch bend times %.2f", (v - 64) / 24.0);
    if(n == "POffsetHz") {
        const double o = (v - 64) / 64.0;
        return signedText(15.0 * o * std::sqrt(std::fabs(o)), L"%.2f Hz");
    }
    if(n == "PBandwidth" && grp == "GlobalPar") {
        const double b = (v - 64) / 64.0;
        return fmtw(L"detune times %.2f",
                    std::pow(2.0, b * std::pow(std::fabs(b), 0.2) * 5.0));
    }
    if(n == "PDelay")
        return iv == 0 ? L"none"
                       : ms((std::pow(50.0, t) - 1.0) * 100.0);
    if(n == "Poscilphase" || n == "PFMoscilphase")
        return fmtw(L"%.0f degrees", (v - 64) * 360.0 / 128.0);
    if(n == "PFMVolumeDamp")
        return iv == 64 ? L"64, none" : centredPercent(v);
    if(n == "Unison_frequency_spread")
        return fmtw(L"%.1f cents", (t * 2.0) * (t * 2.0) * 50.0);
    if(n == "Unison_phase_randomness" || n == "Unison_stereo_spread" ||
       n == "Unison_vibratto")
        return pct();
    if(n == "Unison_vibratto_speed")
        return hz(1.0 / (0.25 * std::pow(2.0, (1.0 - t) * 4.0)));
    if(grp == "padpars" && n == "PVolume")
        return fmtw(L"%.1f dB", -60.0 * (1.0 - v / 96.0));
    if(n == "Php.freqmult" || n == "Php.modulator.freq")
        return L"times " + std::to_wstring((int)std::floor(std::pow(2.0, 5.0 * t)));
    if(n == "Php.width")
        return fmtw(L"%.0f %%", (v + 22) / 150.0 * (v + 22) / 150.0 * 100.0);
    if(grp == "subpars" && n == "Pbandwidth")
        return fmtw(L"%.0f %%", t * 100.0);
    if(n == "Pbwscale")
        return iv == 64 ? L"0 %, constant" : centredPercent(v);

    //oscillators
    if(n == "Prand") {
        if(iv == 64)
            return L"64, none";
        if(iv < 64)
            return fmtw(L"whole wave %.0f %%", (64 - v) * 100.0 / 64.0);
        return fmtw(L"each harmonic %.0f %%",
                    (v - 64) / 64.0 * (v - 64) / 64.0 * 100.0);
    }
    if(n == "magnitude") {
        if(iv == 64)
            return L"off";
        return iv > 64 ? fmtw(L"%.0f %%", (v - 64) * 100.0 / 63.0)
                       : fmtw(L"%.0f %%, inverted", (64 - v) * 100.0 / 64.0);
    }
    if(n == "phase")
        return fmtw(L"%.0f degrees", (v - 64) * 180.0 / 64.0);

    //resonance
    if(n == "PmaxdB")
        return std::to_wstring(iv) + L" dB";

    //effects: their volume and the type's own settings
    if(n == "Pvolume" && (grp == "sysefx" || grp == "insefx" ||
                          grp == "partefx"))
        return grp == "sysefx" ? pct() : L"wet " + pct();
    if(n == "Plrcross")
        return pct();
    if(n == "Pfreq" && (grp == "Chorus" || grp == "Alienwah" ||
                        grp == "DynamicFilter"))
        return hz((std::pow(2.0, t * 10.0) - 1.0) * 0.03);
    if(n == "lfo.Pfreq")
        return hz((std::pow(2.0, t * 10.0) - 1.0) * 0.03);
    if(n == "Pfreqrnd" || n == "lfo.Prandomness")
        return pct();
    if(n == "PStereo" || n == "lfo.Pstereo")
        return fmtw(L"%.0f degrees", (v - 64) * 360.0 / 127.0);
    if(grp == "Reverb") {
        if(n == "Ptime")
            return fmtw(L"%.2f s", std::pow(60.0, t) - 0.97);
        if(n == "Pidelay") {
            const double d = (50.0 * t) * (50.0 * t) - 1.0;
            return d <= 0 ? L"none" : ms(d);
        }
        if(n == "Pidelayfb")
            return fmtw(L"%.0f %%", v * 100.0 / 128.0);
        if(n == "Plohidamp")
            return iv <= 64 ? L"off" : fmtw(L"%.0f %%", (v - 64) * 100.0 / 63.0);
        if(n == "Proomsize") {
            const double r = iv == 0 ? 64 : v;
            return fmtw(L"size times %.2f",
                        r < 64 ? std::pow(10.0, (r - 64) / 64.0)
                               : std::pow(100.0, (r - 64) / 64.0));
        }
        if(n == "Pbandwidth")
            return fmtw(L"%.0f cents", t * t * 200.0);
    }
    if(grp == "Echo") {
        if(n == "Pdelay")
            return ms(t * 1500.0);
        if(n == "Plrdelay") {
            const double x = std::pow(2.0, std::fabs(v - 64) * 9.0 / 64.0) - 1.0;
            return signedText(v < 64 ? -x : x, L"%.1f ms");
        }
        if(n == "Pfb")
            return fmtw(L"%.0f %%", v * 100.0 / 128.0);
        if(n == "Phidamp")
            return pct();
    }
    if(grp == "Chorus") {
        if(n == "Pdepth")
            return ms(std::pow(8.0, 2.0 * t) - 1.0);
        if(n == "Pdelay")
            return ms(std::pow(10.0, 2.0 * t) - 1.0);
        if(n == "Pfeedback")
            return centredPercent(v);
    }
    if(grp == "Alienwah") {
        if(n == "Pdepth")
            return pct();
        if(n == "Pfeedback")
            return centredPercent(v);
        if(n == "Pdelay")
            return std::to_wstring(iv) + L" samples";
        if(n == "Pphase")
            return fmtw(L"%.0f degrees", (v - 64) * 180.0 / 64.0);
    }
    if(grp == "Phaser") {
        if(n == "Pfb")
            return centredPercent(v);
        if(n == "Pdepth" || n == "Poffset" || n == "Pphase" || n == "Pwidth" ||
           n == "Pdistortion")
            return pct();
    }
    if(grp == "Distortion" || grp == "Sympathetic") {
        if(n == "Plevel")
            return fmtw(L"%.1f dB", 60.0 * t - 40.0);
        if(n == "Poffset")
            return centredPercent(v);
        if(n == "Pdrive" && grp == "Sympathetic")
            return fmtw(L"%.1f dB", 6.02 * (v - 65) / 128.0 - 6.02);
        if(n == "Pdrive" || n == "Pfuncpar")
            return pct();
        if(n == "Pq")
            return fmtw(L"%.1f %%", 87.3 + 0.1 * v);
        if(n == "Punison_frequency_spread")
            return fmtw(L"%.1f cents", (v / 63.5) * (v / 63.5) * 25.0);
    }
    if(grp == "DynamicFilter") {
        if(n == "Pdepth")
            return fmtw(L"%.2f octaves", 5.0 * t * t);
        if(n == "Pampsns" || n == "Pampsmooth")
            return pct();
        if(n == "Pampsnsinv")
            return iv == 0 ? L"off" : L"inverted";
    }
    if(grp == "filter" && grp2 == "EQ") {
        if(n == "Pfreq")
            return hz(600.0 * std::pow(30.0, (v - 64) / 64.0));
        if(n == "Pgain")
            return signedText(30.0 * (v - 64) / 64.0, L"%.1f dB");
        if(n == "Pq")
            return fmtw(L"Q %.2f", std::pow(30.0, (v - 64) / 64.0));
    }
    if(grp == "Reverse") {
        if(n == "Pdelay")
            return ms((v + 1) * 31.25);
        if(n == "Pphase")
            return pct();
    }

    //controllers
    if(n == "portamento.time")
        return ms(20.0 * std::pow(100.0, t));
    if(n == "portamento.pitchthresh")
        return std::to_wstring(iv) + L" semitones";
    if(n == "portamento.updowntimestretch") {
        if(iv == 64)
            return L"64, up and down equal";
        return iv > 64 ? fmtw(L"glides down %.0f %% shorter",
                              (1.0 - std::pow(0.1, (v - 64) / 63.0)) * 100.0)
                       : fmtw(L"glides up %.0f %% shorter",
                              (1.0 - std::pow(0.1, (64 - v) / 64.0)) * 100.0);
    }
    if(n == "filtercutoff.depth")
        return fmtw(L"up to %.2f octaves", v / 64.0 * 3.32);
    if(n == "resonancecenter.depth")
        return fmtw(L"up to %.2f octaves", v / 64.0 * 1.585);
    if(n == "panning.depth" || n == "filterq.depth")
        return fmtw(L"%.0f %%", v * 100.0 / 64.0);
    if(endsWith(n, ".depth") || n == "portamento.propRate" ||
       n == "portamento.propDepth")
        return pct();

    //parts, master, tuning
    if(n == "Pvolume" && (grp == "part" || grp.empty()))
        return signedText((v - 96) / 96.0 * 40.0, L"%.1f dB");
    if(n == "volume" && grp.empty())
        return signedText((v - 96) / 96.0 * 40.0, L"%.1f dB");
    if(n == "Pveloffs")
        return centredPercent(v);
    if(n == "info.Ptype") {
        static const wchar_t *types[] = {L"none", L"piano",
            L"chromatic percussion", L"organ", L"guitar", L"bass",
            L"solo strings", L"ensemble", L"brass", L"reed", L"pipe",
            L"synth lead", L"synth pad", L"synth effects", L"ethnic",
            L"percussive", L"sound effects"};
        return iv >= 0 && iv < 17 ? types[iv] : std::to_wstring(iv);
    }
    if(n == "Pglobalfinedetune")
        return signedText(v - 64, L"%.0f cents");
    if(n == "Pscaleshift")
        return signedText(v - 64, L"%.0f scale degrees");
    if(n == "Pmapsize")
        return std::to_wstring(iv) + L" keys";

    //no unit: where the value sits between its ends
    return pct();
}

std::wstring formatValue(const Param &p, double v)
{
    if(!p.options.empty() || p.type == 'T' || p.type == 's')
        return std::wstring();
    const int iv = (int)std::lround(v);
    const bool int127 = p.type != 'f' && p.min == 0 && p.max == 127;

    //Panning: 64 is the centre; some panners use 0 for "random". Not the
    //depth of the panning controller, nor "PAnote" (the note for A).
    const std::wstring wname = widen(p.name);
    if(int127 && contains(p.label + L" " + wname, L"panning") &&
       !contains(wname, L"depth") && !contains(p.label, L"depth")) {
        //the engines' panning: 0 is random (ADnote, PADnote, SUBnote)
        if(iv == 0 && (p.name == "PPanning" || contains(p.doc, L"random")))
            return L"random";
        if(iv == 64)
            return L"centre";
        if(iv < 64)
            return L"left " + percent((64 - v) * 100.0 / 64.0);
        return L"right " + percent((v - 64) * 100.0 / 63.0);
    }
    //Fine detune: 8192 is no detune
    if(p.type != 'f' && p.min == 0 && p.max == 16383 &&
       contains(widen(p.name), L"detune")) {
        const int d = iv - 8192;
        return d == 0 ? L"0, none" : (d > 0 ? L"+" : L"") + std::to_wstring(d);
    }
    //Key ranges
    if(int127 && (p.name == "Pminkey" || p.name == "Pmaxkey" ||
                  p.name == "Pfirstkey" || p.name == "Plastkey" ||
                  p.name == "Pmiddlenote" || p.name == "PAnote" ||
                  p.name == "Pinvertupdowncenter" || p.name == "Pbasenote"))
        return noteName(iv);
    //Key shift stored as 64 + semitones
    if(int127 && p.name == "Pkeyshift") {
        const int d = iv - 64;
        return (d > 0 ? L"+" : L"") + std::to_wstring(d) + L" semitones";
    }
    //Every other 0 to 127 setting without a unit
    if(int127 && p.unit.empty())
        return formatZyn(p, v, iv);
    return std::wstring();
}

}
}
