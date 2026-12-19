/*
 * Dude Tested antenna analysis for NanoVNA-D
 *
 * Finds the SWR dip in the current S11 sweep (with sub-point interpolation),
 * the 2:1 bandwidth, open / flat-response cases, and keeps the band presets
 * and their saved-calibration lookup. The full-screen interface
 * (vna_modules/dt_ui.c) draws the results.
 *
 * This file is included from measure.c (inside plot.c).
 *
 * This is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 3, or (at your option)
 * any later version.
 */
#ifdef __DT_ANALYZER__
#ifndef DT_BANDS_ALL
#define DT_BANDS_ALL DT_BAND_COUNT   // a build without the custom range (the ports define only DT_BAND_COUNT)
#endif

//------------------------------------------------------------------------------
// Band presets (ITU Region 2 / US base edges). Menu groups: see DT_BAND_* in
// nanovna.h. Region 1/3 edges come from dt_edge_ov via dt_band_lo/hi.
//------------------------------------------------------------------------------
const dt_band_t dt_bands[DT_BANDS_ALL] = {
  {  1800000,   2000000, "160m"},
  {  3500000,   4000000, "80m" },
  {  5330500,   5406500, "60m" },
  {  7000000,   7300000, "40m" },
  { 10100000,  10150000, "30m" },
  { 14000000,  14350000, "20m" },
  { 18068000,  18168000, "17m" },
  { 21000000,  21450000, "15m" },
  { 24890000,  24990000, "12m" },
  { 28000000,  29700000, "10m" },
  { 50000000,  54000000, "6m"  },
  {144000000, 148000000, "2m"  },
  {222000000, 225000000, "1.25m"},
  {420000000, 450000000, "70cm"},
  {902000000, 928000000, "33cm"},
  {1240000000U, 1300000000U, "23cm"},
  // LoRa / ISM (Meshtastic, sensors, gateways)
  {433050000, 434790000, "LoRa 433"},
  {863000000, 870000000, "LoRa 868"},
  {902000000, 928000000, "LoRa 915"},
  // Other services (antenna checks)
  {118000000, 137000000, "Airband"},
  {151820000, 154600000, "MURS"},
  {156000000, 162025000, "Marine"},
  {462550000, 467725000, "GMRS/FRS"},
  { 26965000,  27405000, "CB"},
#if DT_BAND_COUNT > 24
  // ADS-B aircraft receivers (from chevybowtie's pull request #104): the V2 family and DipStick Lite.
  // Edges are wider than the signal, so the sweep shows an antenna's dip. 978 sits in the LoRa / 33cm
  // calibration range; 1090 in the 1 to 3 GHz one (V2 family) or the ADS-B one (Lite). New bands go at the end: saved results and the
  // power-on band are stored by index.
  { 968000000,  988000000, "ADS-B 978"},
  {1080000000, 1100000000, "ADS-B 1090"},
#endif
#ifdef DT_CUSTOM_RANGE
  // The range the user typed (DT_BAND_CUSTOM). Its edges are dt_custom_lo and dt_custom_hi.
  {0, 0, "Custom"},
#endif
};

// Sparse ITU edge overrides (flash). Bands not listed keep dt_bands[] edges.
static const struct { uint8_t band, region; freq_t lo, hi; } dt_edge_ov[] = {
  { 0, DT_ITU_R1,   1810000UL,   2000000UL },  // 160m from 1.81
  { 1, DT_ITU_R1,   3500000UL,   3800000UL },  // 80m to 3.8
  { 2, DT_ITU_R1,   5258500UL,   5406500UL },  // 60m: the UK's 11 segments, 5.2585-5.4065 (covers WRC-15's 5.3515-5.3665)
  { 3, DT_ITU_R1,   7000000UL,   7200000UL },  // 40m to 7.2
  {10, DT_ITU_R1,  50000000UL,  52000000UL },  // 6m to 52
  {11, DT_ITU_R1, 144000000UL, 146000000UL },  // 2m to 146
  {13, DT_ITU_R1, 430000000UL, 440000000UL },  // 70cm 430-440
  { 1, DT_ITU_R3,   3500000UL,   3900000UL },  // 80m to 3.9
  { 3, DT_ITU_R3,   7000000UL,   7200000UL },  // 40m to 7.2
  {13, DT_ITU_R3, 420000000UL, 440000000UL },  // 70cm to 440
};

freq_t dt_target_freq = 0;   // 0 = use sweep center
int8_t dt_band = -1;         // -1 = no band preset
#ifdef DT_CUSTOM_RANGE
freq_t dt_custom_lo, dt_custom_hi;   // the custom range (dt_ui.c sets and stores it); hi 0 = none set
#endif
int8_t dt_mode = DT_MODE_BAND;
int8_t dt_itu = DT_ITU_R2;

//------------------------------------------------------------------------------
// Operating-mode targets by ITU region. Midpoint of the IARU segment for that
// mode, or a calling / centre-of-activity frequency for AM / FM / FT8.
// Index 0 = Region 1, 1 = Region 2, 2 = Region 3. 0 Hz = mode not used.
// Sources: IARU R1/R2/R3 HF plans, ARRL band plan (R2), Considerate Operator guide.
//------------------------------------------------------------------------------
static const freq_t dt_mode_hz[3][DT_BAND_COUNT][DT_MODE_COUNT - 1] = {
  { /* Region 1 (Europe / Africa) */
    /*            CW         DIGITAL         SSB            AM            FM */
    /* 160m  */ { 1824000UL,  1839000UL,  1921500UL,  1855000UL,         0 },
    /* 80m   */ { 3535000UL,  3585000UL,  3700000UL,         0,         0 },
    /* 60m   */ { 5360500UL,  5360500UL,  5359000UL,         0,         0 },
    /* 40m   */ { 7020000UL,  7074000UL,  7125000UL,         0,         0 },
    /* 30m   */ {10115000UL, 10140000UL,         0,         0,         0 },
    /* 20m   */ {14035000UL, 14084500UL, 14231000UL, 14286000UL,         0 },
    /* 17m   */ {18084000UL, 18105000UL, 18139000UL,         0,         0 },
    /* 15m   */ {21035000UL, 21090000UL, 21300500UL,         0,         0 },
    /* 12m   */ {24905000UL, 24925000UL, 24960000UL,         0,         0 },
    /* 10m   */ {28035000UL, 28110000UL, 28660000UL, 29100000UL, 29600000UL },
    /* 6m    */ {50050000UL, 50300000UL, 50200000UL,         0, 51510000UL },
    /* 2m    */ {144075000UL,144900000UL,144300000UL,       0,145500000UL },
    /* 1.25m */ {222075000UL,223580000UL,222100000UL,        0,223500000UL },
    /* 70cm  */ {432085000UL,        0, 432200000UL,         0,433500000UL },
    /* 33cm  */ {902100000UL,        0, 902100000UL,         0,927500000UL },
    /* 23cm  */ {1296100000UL,       0,1296100000UL,         0,1294500000UL },
    /* LoRa433*/{        0, 433920000UL,         0,         0,         0 },
    /* LoRa868*/{        0, 866500000UL,         0,         0,         0 },
    /* LoRa915*/{        0, 915000000UL,         0,         0,         0 },
    /* Air   */ {        0,         0,         0, 127500000UL,         0 },
    /* MURS  */ {        0,         0,         0,         0, 153210000UL },
    /* Marine*/ {        0,         0,         0,         0, 159012500UL },
    /* GMRS  */ {        0,         0,         0,         0, 465137500UL },
    /* CB    */ {        0,         0,  27385000UL,  27185000UL,         0 },
#if DT_BAND_COUNT > 24
    /* ADS978*/ {        0, 978000000UL,         0,         0,         0 },
    /* ADS1090*/{        0,1090000000UL,         0,         0,         0 },
#endif
  },
  { /* Region 2 (Americas) — ARRL / FCC Extra */
    /* 160m  */ { 1821500UL,  1805000UL,  1921500UL,  1885000UL,         0 },
    /* 80m   */ { 3535000UL,  3585000UL,  3800000UL,  3885000UL,         0 },
    /* 60m   */ { 5360500UL,  5360500UL,  5359000UL,         0,         0 },
    /* 40m   */ { 7035000UL,  7097500UL,  7212500UL,  7290000UL,         0 },
    /* 30m   */ {10115000UL, 10140000UL,         0,         0,         0 },
    /* 20m   */ {14035000UL, 14082500UL, 14250000UL, 14286000UL,         0 },
    /* 17m   */ {18084000UL, 18105000UL, 18139000UL,         0,         0 },
    /* 15m   */ {21035000UL, 21090000UL, 21325000UL,         0,         0 },
    /* 12m   */ {24905000UL, 24925000UL, 24960000UL,         0,         0 },
    /* 10m   */ {28035000UL, 28110000UL, 28650000UL, 29100000UL, 29600000UL },
    /* 6m    */ {50050000UL, 50700000UL, 50200000UL,         0, 52525000UL },
    /* 2m    */ {144050000UL,145000000UL,144200000UL,        0,146520000UL },
    /* 1.25m */ {222075000UL,223580000UL,222100000UL,        0,223500000UL },
    /* 70cm  */ {432085000UL,        0, 432100000UL,         0,446000000UL },
    /* 33cm  */ {902100000UL,        0, 902100000UL,         0,927500000UL },
    /* 23cm  */ {1296100000UL,       0,1296100000UL,         0,1294500000UL },
    /* LoRa433*/{        0, 433920000UL,         0,         0,         0 },
    /* LoRa868*/{        0, 866500000UL,         0,         0,         0 },
    /* LoRa915*/{        0, 915000000UL,         0,         0,         0 },
    /* Air   */ {        0,         0,         0, 127500000UL,         0 },
    /* MURS  */ {        0,         0,         0,         0, 153210000UL },
    /* Marine*/ {        0,         0,         0,         0, 159012500UL },
    /* GMRS  */ {        0,         0,         0,         0, 465137500UL },
    /* CB    */ {        0,         0,  27385000UL,  27185000UL,         0 },
#if DT_BAND_COUNT > 24
    /* ADS978*/ {        0, 978000000UL,         0,         0,         0 },
    /* ADS1090*/{        0,1090000000UL,         0,         0,         0 },
#endif
  },
  { /* Region 3 (Asia-Pacific) — IARU R3 2024 */
    /* 160m  */ { 1815000UL,  1835000UL,  1920000UL,  1855000UL,         0 },
    /* 80m   */ { 3517500UL,  3573000UL,  3750000UL,         0,         0 },
    /* 60m   */ { 5360500UL,  5360500UL,  5359000UL,         0,         0 },
    /* 40m   */ { 7015000UL,  7074000UL,  7130000UL,         0,         0 },
    /* 30m   */ {10120000UL, 10140000UL,         0,         0,         0 },
    /* 20m   */ {14035000UL, 14090000UL, 14231000UL, 14286000UL,         0 },
    /* 17m   */ {18084000UL, 18105000UL, 18139000UL,         0,         0 },
    /* 15m   */ {21035000UL, 21090000UL, 21300500UL,         0,         0 },
    /* 12m   */ {24905000UL, 24925000UL, 24960000UL,         0,         0 },
    /* 10m   */ {28035000UL, 28110000UL, 28660000UL, 29100000UL, 29600000UL },
    /* 6m    */ {50050000UL, 50300000UL, 50200000UL,         0, 52525000UL },
    /* 2m    */ {144050000UL,144900000UL,144200000UL,        0,146500000UL },
    /* 1.25m */ {222075000UL,223580000UL,222100000UL,        0,223500000UL },
    /* 70cm  */ {432085000UL,        0, 432100000UL,         0,433500000UL },
    /* 33cm  */ {902100000UL,        0, 902100000UL,         0,927500000UL },
    /* 23cm  */ {1296100000UL,       0,1296100000UL,         0,1294500000UL },
    /* LoRa433*/{        0, 433920000UL,         0,         0,         0 },
    /* LoRa868*/{        0, 866500000UL,         0,         0,         0 },
    /* LoRa915*/{        0, 915000000UL,         0,         0,         0 },
    /* Air   */ {        0,         0,         0, 127500000UL,         0 },
    /* MURS  */ {        0,         0,         0,         0, 153210000UL },
    /* Marine*/ {        0,         0,         0,         0, 159012500UL },
    /* GMRS  */ {        0,         0,         0,         0, 465137500UL },
    /* CB    */ {        0,         0,  27385000UL,  27185000UL,         0 },
#if DT_BAND_COUNT > 24
    /* ADS978*/ {        0, 978000000UL,         0,         0,         0 },
    /* ADS1090*/{        0,1090000000UL,         0,         0,         0 },
#endif
  },
};

static const char *const dt_mode_names[DT_MODE_COUNT] = {
  "BAND", "CW", "DIGITAL", "SSB", "AM", "FM"
};
static const char *const dt_itu_names[4] = { "Region 2", "Region 1", "Region 2", "Region 3" };

const char *dt_mode_name(int mode) {
  if (mode < 0 || mode >= DT_MODE_COUNT) return dt_mode_names[DT_MODE_BAND];
  return dt_mode_names[mode];
}

const char *dt_itu_name(int region) {
  if (region < DT_ITU_R1 || region > DT_ITU_R3) region = DT_ITU_R2;
  return dt_itu_names[region];
}

static int dt_itu_table(void) {
  if (dt_itu == DT_ITU_R1) return 0;
  if (dt_itu == DT_ITU_R3) return 2;
  return 1;
}

freq_t dt_band_lo(int b) {
#ifdef DT_CUSTOM_RANGE
  if (b == DT_BAND_CUSTOM) return dt_custom_lo;
#endif
  if (b < 0 || b >= DT_BAND_COUNT) return 0;
  for (unsigned i = 0; i < sizeof dt_edge_ov / sizeof dt_edge_ov[0]; i++)
    if (dt_edge_ov[i].band == (uint8_t)b && dt_edge_ov[i].region == (uint8_t)dt_itu)
      return dt_edge_ov[i].lo;
  return dt_bands[b].lo;
}

freq_t dt_band_hi(int b) {
#ifdef DT_CUSTOM_RANGE
  if (b == DT_BAND_CUSTOM) return dt_custom_hi;
#endif
  if (b < 0 || b >= DT_BAND_COUNT) return 0;
  for (unsigned i = 0; i < sizeof dt_edge_ov / sizeof dt_edge_ov[0]; i++)
    if (dt_edge_ov[i].band == (uint8_t)b && dt_edge_ov[i].region == (uint8_t)dt_itu)
      return dt_edge_ov[i].hi;
  return dt_bands[b].hi;
}

freq_t dt_band_center(int b) {
  freq_t lo = dt_band_lo(b), hi = dt_band_hi(b);
  return lo + (hi - lo) / 2;
}

void dt_mode_apply(void);   // below (nanovna.h declares it; the simulators stub that header)

void dt_itu_apply(int region) {
  if (region < DT_ITU_R1 || region > DT_ITU_R3) region = DT_ITU_R2;
  dt_itu = (int8_t)region;
  dt_mode_apply();
}

freq_t dt_mode_target(int band, int mode) {
  if (band < 0 || band >= DT_BANDS_ALL) return 0;
  if (mode <= DT_MODE_BAND || mode >= DT_MODE_COUNT)
    return dt_band_center(band);
#ifdef DT_CUSTOM_RANGE
  if (band == DT_BAND_CUSTOM) return 0;            // a typed range has no band plan: its middle only
#endif
  return dt_mode_hz[dt_itu_table()][band][mode - 1];
}

void dt_mode_apply(void) {
  if (dt_band < 0) { dt_target_freq = 0; return; }
  if (dt_mode < DT_MODE_BAND || dt_mode >= DT_MODE_COUNT) dt_mode = DT_MODE_BAND;
  freq_t f = dt_mode_target(dt_band, dt_mode);
  if (!f) { dt_mode = DT_MODE_BAND; f = dt_mode_target(dt_band, DT_MODE_BAND); }
  dt_target_freq = f;
}

int dt_mode_cycle(int dir) {
  if (dt_band < 0) return dt_mode;
  int m = dt_mode;
  for (int i = 0; i < DT_MODE_COUNT; i++) {
    m += dir > 0 ? 1 : -1;
    if (m >= DT_MODE_COUNT) m = 0;
    if (m < 0) m = DT_MODE_COUNT - 1;
    if (dt_mode_target(dt_band, m)) { dt_mode = (int8_t)m; dt_mode_apply(); return dt_mode; }
  }
  dt_mode = DT_MODE_BAND;
  dt_mode_apply();
  return dt_mode;
}

#define DT_DIP_BELOW   0x01  // minimum at first point: real dip is below the sweep
#define DT_DIP_ABOVE   0x02  // minimum at last point: real dip is above the sweep
#define DT_BW_VALID    0x04  // SWR <= 2 somewhere
#define DT_BW_EDGE_LO  0x08  // 2:1 region runs off the low end of the sweep
#define DT_BW_EDGE_HI  0x10  // 2:1 region runs off the high end of the sweep
#define DT_FLAT        0x20  // no real dip (dummy load, broadband or very lossy feedline)
#define DT_OPEN        0x40  // total reflection on most of the sweep: open / short / nothing connected
#define DT_VALID       0x80

#define DT_SWR_OK      2.0f
#define DT_FLAT_DELTA  0.05f
// "No load" when most points reflect everything (|G| over 0.99, an infinite SWR) and none dips under
// 10:1. Not "every point": one stray point under 0.99, or a calibration's own error on a few, turned
// an open port into HI, steadily or sweep by sweep (#170). A dip under 10:1, even a narrow one (a
// magnetic loop), is an antenna; a 20m dipole seen on 17m reads about 0.96 and stays HI.
#define DT_OPEN_SWR    10.0f

static struct {
  freq_t f_dip;
  freq_t bw_lo, bw_hi;
  float  swr, r, x;
  uint8_t flags;
} dt;

//------------------------------------------------------------------------------
// Analysis of the current sweep
//------------------------------------------------------------------------------
static float dt_swr_at(int i) { return swr(i, measured[0][i]); }

// Frequency where SWR crosses 'level' between points i (inside) and j (outside)
static freq_t dt_cross(int i, int j, float level) {
  float si = dt_swr_at(i), sj = dt_swr_at(j);
  float t = vna_isinff(sj) ? 0.0f : (level - si) / (sj - si);
  if (t < 0.0f) t = 0.0f;
  if (t > 1.0f) t = 1.0f;
  int32_t df = (int32_t)getFrequency(j) - (int32_t)getFrequency(i);
  return getFrequency(i) + (int32_t)(t * df);
}

static void prepare_dt_analyzer(uint8_t type, uint8_t update_mask) {
  (void)type;
  if (!(update_mask & MEASURE_UPD_SWEEP)) return;
  int n = sweep_points, imin = 0, nfull = 0;
  float smin = INFINITY, smax = 0.0f;
  for (int i = 0; i < n; i++) {
    float s = dt_swr_at(i);
    if (vna_isinff(s)) nfull++;                      // reflects everything
    if (s < smin) { smin = s; imin = i; }
    if (s > smax) smax = s;
  }
  dt.flags = DT_VALID;
  dt.swr = smin;
  if (2 * nfull > n && smin >= DT_OPEN_SWR) {        // nothing usable to measure
    dt.flags |= DT_OPEN;
    return;
  }
  if (smax - smin < DT_FLAT_DELTA) dt.flags |= DT_FLAT;
  dt.r = resistance(imin, measured[0][imin]);
  dt.x = reactance(imin, measured[0][imin]);
  dt.f_dip = getFrequency(imin);
  if (imin == 0)          dt.flags |= DT_DIP_BELOW;
  else if (imin == n - 1) dt.flags |= DT_DIP_ABOVE;
  else {
    // Parabolic fit through 3 points around the minimum for a finer dip frequency
    float y0 = dt_swr_at(imin - 1), y1 = smin, y2 = dt_swr_at(imin + 1);
    float den = y0 - 2.0f * y1 + y2;
    if (!vna_isinff(y0) && !vna_isinff(y2) && den > 0.0f) {
      float d = 0.5f * (y0 - y2) / den;
      if (d > -0.5f && d < 0.5f)
        dt.f_dip = getFrequency(imin) + (int32_t)(d * (float)getFrequencyStep());
    }
  }
  if (smin <= DT_SWR_OK) {                           // 2:1 bandwidth around the dip
    int l = imin, r = imin;
    dt.flags |= DT_BW_VALID;
    while (l > 0     && dt_swr_at(l - 1) <= DT_SWR_OK) l--;
    while (r < n - 1 && dt_swr_at(r + 1) <= DT_SWR_OK) r++;
    if (l == 0)     { dt.bw_lo = getFrequency(0);     dt.flags |= DT_BW_EDGE_LO; }
    else              dt.bw_lo = dt_cross(l, l - 1, DT_SWR_OK);
    if (r == n - 1) { dt.bw_hi = getFrequency(n - 1); dt.flags |= DT_BW_EDGE_HI; }
    else              dt.bw_hi = dt_cross(r, r + 1, DT_SWR_OK);
  }
}

//------------------------------------------------------------------------------
// Results for the full-screen interface
//------------------------------------------------------------------------------
void dt_analyze(dt_result_t *out) {
  prepare_dt_analyzer(0, MEASURE_UPD_SWEEP);
  out->flags = dt.flags;
  out->swr = dt.swr; out->r = dt.r; out->x = dt.x;
  out->f_dip = dt.f_dip; out->bw_lo = dt.bw_lo; out->bw_hi = dt.bw_hi;
  out->stamp = 0;                                  // the easter egg lives on the About screen now
}

//------------------------------------------------------------------------------
// Reference impedance: calibration is always against the 50 ohm LOAD; in 75 ohm
// mode SWR and the Smith chart are worked out against 75 ohm instead.
//------------------------------------------------------------------------------
float dt_port_z(void) { return (DT_CFG_FLAGS_RAW & DT_FLAG_Z75) ? 75.0f : 50.0f; }

static void dt_rereference(const float *v, float *o) {
  float z = dt_port_z();
  if (z == 50.0f) { o[0] = v[0]; o[1] = v[1]; return; }
  // Z = 50 (1 + G) / (1 - G), then G' = (Z - z) / (Z + z)
  float dr = 1.0f - v[0], di = -v[1], l = dr * dr + di * di;
  if (l < 1e-12f) { o[0] = 1; o[1] = 0; return; }
  float zr = 50.0f * (2.0f * dr / l - 1.0f), zi = 50.0f * (2.0f * v[1] / l);
  float nr = zr - z, mr = zr + z, ml = mr * mr + zi * zi;
  o[0] = (nr * mr + zi * zi) / ml;
  o[1] = (zi * mr - nr * zi) / ml;
}

void dt_point(int i, float *gr, float *gi, float *r, float *x) {
  if (i < 0) i = 0;
  if (i >= sweep_points) i = sweep_points - 1;
  const float *v = measured[0][i];
  float g[2];
  dt_rereference(v, g);
  *gr = g[0]; *gi = g[1];
  *r = resistance(i, v); *x = reactance(i, v);
}

void dt_at_freq(freq_t f, float *s, float *r, float *x) {
  int i = 0;
  if (frequency1 > frequency0 && sweep_points >= 2 && f > frequency0)
    i = f >= frequency1 ? sweep_points - 1
                        : (int)(((uint64_t)(f - frequency0) * (sweep_points - 1) + (frequency1 - frequency0) / 2) / (frequency1 - frequency0));
  const float *v = measured[0][i];
  *s = swr(i, v); *r = resistance(i, v); *x = reactance(i, v);
}

float dt_swr_point(int i) {
  if (i < 0) i = 0;
  if (i >= sweep_points) i = sweep_points - 1;
  return dt_swr_at(i);
}

float dt_swr_at_freq(freq_t f) {
  if (frequency1 <= frequency0 || sweep_points < 2) return dt_swr_point(0);
  if (f <= frequency0) return dt_swr_point(0);
  if (f >= frequency1) return dt_swr_point(sweep_points - 1);
  return dt_swr_point((int)((uint64_t)(f - frequency0) * (sweep_points - 1) / (frequency1 - frequency0)));
}

//------------------------------------------------------------------------------
// Band selection
//------------------------------------------------------------------------------
void dt_enter(void) {
  // One SWR trace on S11, other traces off
  set_trace_type(0, TRC_SWR, 0);
  for (int t = 1; t < TRACES_MAX; t++)
    if (trace[t].enabled) set_trace_enable(t, false);
  if (!trace[0].enabled) set_trace_enable(0, true);
  dt.flags = 0;
  plot_set_measure_mode(MEASURE_DT_ANALYZER);
}

// Saved slot whose calibration covers [lo, hi] with the smallest span
// Where a calibration came from, best first: made on this unit, restored from the card at the
// first start, imported from the stock firmware's slots, built-in starter.
static int dt_cal_rank(const properties_t *p) {
  return p->_reserved == DT_CAL_STARTER ? 3 : p->_reserved == DT_CAL_IMPORTED ? 2 : p->_reserved == DT_CAL_FROM_SD ? 1 : 0;
}

// The calibration to use for lo..hi. One made on this unit always wins over one that was only
// brought in: a narrower imported calibration used to beat a fresh HF ALL, and its readings then
// could not be fixed by calibrating again (issue #95). Within the same origin the narrowest
// range wins, so "This band only" still beats a whole-range calibration.
static int dt_find_cal_slot(freq_t lo, freq_t hi) {
  int best = -1, best_rank = 0;
  freq_t best_span = 0;
  for (int id = 0; id < SAVEAREA_MAX; id++) {
    const properties_t *p = get_properties(id);
    if (p == NULL || !(p->_cal_status & CALSTAT_APPLY)) continue;
    if (p->_cal_frequency0 > lo || p->_cal_frequency1 < hi) continue;
    freq_t span = p->_cal_frequency1 - p->_cal_frequency0;
    int rank = dt_cal_rank(p);
    if (best < 0 || rank < best_rank || (rank == best_rank && span < best_span)) { best = id; best_rank = rank; best_span = span; }
  }
  return best;
}

int dt_cal_slot_for(freq_t lo, freq_t hi) { return dt_find_cal_slot(lo, hi); }

#ifdef DT_S21
//------------------------------------------------------------------------------
// PORT 2 (DT-2.0): loss or gain through whatever joins PORT 1 to PORT 2. Every
// sweep measures it (measured[1]); it is a loss only with a calibration that has
// the THRU step (CALSTAT_ET), which divides it by the reading of the bare cable.
//------------------------------------------------------------------------------
// Sweep point i in dB (20 log10 |S21|), never under -120
float dt_s21_db(int i) {
  float re = measured[1][i][0], im = measured[1][i][1], p = re * re + im * im;
  return p < 1e-12f ? -120.0f : vna_log10f_x_10(p);
}

// The same at a frequency inside the sweep, on the line between its two nearest points
float dt_s21_db_at(freq_t f) {
  int n = sweep_points;
  if (n < 2 || f <= frequency0) return dt_s21_db(0);
  if (f >= frequency1) return dt_s21_db(n - 1);
  float pos = (float)(f - frequency0) * (float)(n - 1) / (float)(frequency1 - frequency0);
  int i = (int)pos;
  if (i > n - 2) i = n - 2;
  float a = dt_s21_db(i);
  return a + (dt_s21_db(i + 1) - a) * (pos - (float)i);
}

// What a PORT 2 screen sweeps for band b. Not wide: the band as it is swept everywhere else,
// half a band each side. Wide: from a third of its center to a little past three times it, to
// show a filter's skirts and what it does to the second and third harmonic. The custom range is
// swept as typed either way.
void dt_s21_window(int b, int wide, freq_t *lo, freq_t *hi) {
  freq_t l = dt_band_lo(b), h = dt_band_hi(b), m = (h - l) / 2;
#ifdef DT_CUSTOM_RANGE
  if (b == DT_BAND_CUSTOM) m = 0;
  else
#endif
  if (wide) {
    freq_t c = l / 2 + h / 2;
    *lo = c / 3; *hi = c * 3 + c / 8;                // (23cm: 4.0e9, still inside 32 bits)
    return;
  }
  *lo = l - m; *hi = h + m;
}

// The calibration for a PORT 2 sweep of lo..hi: one that covers it (with the THRU step when
// need_thru). Of those, the one that shows most of the wider window wlo..whi; when two show the
// same, one made on this unit, then the narrower one, which is the finer.
int dt_s21_slot(freq_t lo, freq_t hi, freq_t wlo, freq_t whi, int need_thru) {
  int best = -1, best_rank = 0;
  freq_t best_cover = 0, best_span = 0;
  for (int id = 0; id < SAVEAREA_MAX; id++) {
    const properties_t *p = get_properties(id);
    if (p == NULL || !(p->_cal_status & CALSTAT_APPLY)) continue;
    if (need_thru && !(p->_cal_status & CALSTAT_ET)) continue;
    if (p->_cal_frequency0 > lo || p->_cal_frequency1 < hi) continue;
    freq_t a = p->_cal_frequency0 > wlo ? p->_cal_frequency0 : wlo, b = p->_cal_frequency1 < whi ? p->_cal_frequency1 : whi;
    freq_t cover = b > a ? b - a : 0, span = p->_cal_frequency1 - p->_cal_frequency0;
    int rank = dt_cal_rank(p);
    if (best < 0 || cover > best_cover || (cover == best_cover && (rank < best_rank || (rank == best_rank && span < best_span)))) {
      best = id; best_cover = cover; best_rank = rank; best_span = span;
    }
  }
  return best;
}

// Where the curve crosses `level` between point i (at or above it) and point j next to it (below)
static freq_t dt_s21_cross(int i, int j, float level) {
  float a = dt_s21_db(i), b = dt_s21_db(j);
  float t = a - b > 1e-6f ? (a - level) / (a - b) : 0;
  freq_t fi = getFrequency(i), fj = getFrequency(j);
  return fj >= fi ? fi + (freq_t)(t * (float)(fj - fi)) : fi - (freq_t)(t * (float)(fi - fj));
}

// The shape of the sweep in measured[1]. The passband is where the loss stays within 3 dB of
// the least loss, walked outward from that point: off both ends of the sweep it is no filter
// (unless there is a dip of 10 dB or more in it: a notch), off the low end a low-pass, off the
// high end a high-pass, inside the sweep a band-pass. Under -40 dB everywhere: nothing is
// connected between the ports. A second, closer sweep of the edges is given the first one's
// least loss as ref, so its 3 dB points are measured down from the same level.
void dt_filter_analyze(dt_filter_t *r, float ref) {
  int n = sweep_points, ip = 0, im = 0;
  float pk = -200, mn = 200;
  for (int i = 0; i < n; i++) {
    float d = dt_s21_db(i);
    if (d > pk) { pk = d; ip = i; }
    if (d < mn) { mn = d; im = i; }
  }
  r->f_peak = getFrequency(ip);
  if (ref > -199.0f) pk = ref;
  r->peak_db = pk;
  r->notch_db = mn; r->f_notch = getFrequency(im);
  r->f_lo = frequency0; r->f_hi = frequency1;
  if (n < 3 || pk < -40.0f) { r->type = DT_FILT_NOSIG; return; }
  float lim = pk - 3.0f;
  int a = ip, b = ip;
  if (dt_s21_db(0) >= lim && dt_s21_db(n - 1) >= lim) {
    if (mn > pk - 10.0f) { r->type = DT_FILT_FLAT; return; }
    r->type = DT_FILT_NOTCH;                         // its 3 dB edges, walked out from the deepest point
    a = b = im;
    while (a > 0 && dt_s21_db(a) < lim) a--;
    while (b < n - 1 && dt_s21_db(b) < lim) b++;
    r->f_lo = dt_s21_cross(a, a + 1, lim);
    r->f_hi = dt_s21_cross(b, b - 1, lim);
    return;
  }
  while (a > 0 && dt_s21_db(a - 1) >= lim) a--;
  while (b < n - 1 && dt_s21_db(b + 1) >= lim) b++;
  if (a > 0) r->f_lo = dt_s21_cross(a, a - 1, lim);
  if (b < n - 1) r->f_hi = dt_s21_cross(b, b + 1, lim);
  r->type = a == 0 ? DT_FILT_LOW : b == n - 1 ? DT_FILT_HIGH : DT_FILT_BAND;
}
#endif // DT_S21

//------------------------------------------------------------------------------
// Cable Check. With the far end open, a cable's reflection keeps its size but
// its phase turns steadily with frequency: the slope gives the round-trip delay,
// so the length once the velocity factor is known. The phase at 0 Hz says open
// (0) or short (180 deg), and the size gives the loss: half the return loss.
//------------------------------------------------------------------------------
static float dt_wrap(float a) {
  while (a >  VNA_PI) a -= 2 * VNA_PI;
  while (a < -VNA_PI) a += 2 * VNA_PI;
  return a;
}

static float dt_loss_at(freq_t f) {
  int n = sweep_points, i = 0;
  if (frequency1 > frequency0 && f > frequency0)
    i = f >= frequency1 ? n - 1 : (int)((uint64_t)(f - frequency0) * (n - 1) / (frequency1 - frequency0));
  float m = 0; int k = 0;                            // average a few points: steadier
  for (int j = i - 2; j <= i + 2; j++) if (j >= 0 && j < n) { m += vna_sqrtf(measured[0][j][0] * measured[0][j][0] + measured[0][j][1] * measured[0][j][1]); k++; }
  m /= k;
  if (m > 1) m = 1;
  if (m < 1e-4f) m = 1e-4f;
  return -vna_log10f_x_10(m);                        // one way: half of -20 log10 |G|
}

float dt_cable_loss_at(freq_t f) { return dt_loss_at(f); }

void dt_cable_analyze(dt_cable_t *c, freq_t f_lo, freq_t f_hi) {
  int n = sweep_points;
  c->flags = 0;
  if (n < 8) return;
  // Least squares on the unwrapped phase against frequency (MHz, for float range)
  float prev = 0, unw = 0, sx = 0, sy = 0, sxx = 0, sxy = 0, mag = 0, maxstep = 0;
  for (int i = 0; i < n; i++) {
    const float *v = measured[0][i];
    float ph = vna_atan2f(v[1], v[0]);
    if (i) {
      float d = dt_wrap(ph - prev);
      if (d < 0 ? -d > maxstep : d > maxstep) maxstep = d < 0 ? -d : d;
      unw += d;
    } else unw = ph;
    prev = ph;
    float x = getFrequency(i) * 1e-6f;
    sx += x; sy += unw; sxx += x * x; sxy += x * unw;
    mag += vna_sqrtf(v[0] * v[0] + v[1] * v[1]);
  }
  mag /= n;
  float den = n * sxx - sx * sx;
  if (den <= 0) return;
  float slope = (n * sxy - sx * sy) / den;           // rad per MHz
  float icpt = (sy - slope * sx) / n;                // phase at 0 Hz
  c->flags = DT_CABLE_VALID;
  if (mag < 0.3f) c->flags |= DT_CABLE_LOADED;       // most of the signal is absorbed at the far end
  if (maxstep > 0.75f * VNA_PI) c->flags |= DT_CABLE_ALIAS;
  float e = dt_wrap(icpt);
  if (e > VNA_PI / 2 || e < -VNA_PI / 2) c->flags |= DT_CABLE_SHORT;
  c->delay = -slope / (2 * VNA_PI) * 1e-6f;          // seconds, round trip
  if (c->delay < 0) c->delay = 0;
  c->f_lo = f_lo; c->f_hi = f_hi;
  c->loss_lo = dt_loss_at(f_lo);
  c->loss_hi = dt_loss_at(f_hi);
}

//------------------------------------------------------------------------------
// Coax Test. A line's input impedance with the far end open is -jZ0 cot(bl), and
// with it shorted jZ0 tan(bl): their product is Z0 squared at every frequency,
// whatever the length or velocity factor (and with loss, close to it). Points
// near a quarter-wave resonance, where one of the two is near 0 or infinite,
// are left out: only those where |Zshort / Zopen| is between 0.1 and 10 count.
//------------------------------------------------------------------------------
#define DT_COAX_KEEP 101                        // open-end points kept (every stride-th): 404 bytes
static int16_t dt_open_g[DT_COAX_KEEP][2];      // open-end reflection, x 32000
static uint8_t dt_coax_stride;
static int8_t  dt_coax_slot = -1;
static uint16_t dt_coax_n;

static void dt_coax_sweep(int slot) {
  load_properties(slot);
  dt_sweep_now(cal_frequency0, cal_frequency1, SWEEP_POINTS_MAX);
}

#define DT_COAX_VHF_MAX_M (SWEEP_POINTS_MAX >= 201 ? 10.0f : 5.0f)
int dt_coaxtest_open(dt_cable_t *c) {
  int sa = dt_cal_slot_for(3000000, 28000000), sb = dt_cal_slot_for(50000000, 200000000);
  c->flags = 0;
  dt_coax_slot = -1;
  if (sa < 0 && sb < 0) return -1;
  int s = sa >= 0 ? sa : sb;
  dt_coax_sweep(s);
  dt_cable_analyze(c, s == sa ? 3600000 : 50000000, s == sa ? 28000000 : 146000000);
  // Short cables: the VHF/UHF sweep turns the phase further, so it reads finer. Its
  // points are far apart, though: past about 17 m (201 points) or 8.6 m (101) the phase
  // turns too far between two of them to follow, and just short of that a cable read as
  // shorted. So only cables well inside that go to it, and HF is kept if it is not clean.
  if (s == sa && sb >= 0 && (c->flags & DT_CABLE_VALID) && !(c->flags & DT_CABLE_ALIAS) &&
      299792458.0f * 0.66f * c->delay / 2 < DT_COAX_VHF_MAX_M) {
    uint8_t hf_end = c->flags & DT_CABLE_SHORT;
    dt_coax_sweep(sb);
    dt_cable_analyze(c, 50000000, 146000000);
    if ((c->flags & (DT_CABLE_VALID | DT_CABLE_ALIAS)) == DT_CABLE_VALID && (c->flags & DT_CABLE_SHORT) == hf_end) s = sb;
    else { dt_coax_sweep(sa); dt_cable_analyze(c, 3600000, 28000000); }
  }
  dt_coax_stride = (uint8_t)((sweep_points + DT_COAX_KEEP - 1) / DT_COAX_KEEP);
  dt_coax_n = (sweep_points + dt_coax_stride - 1) / dt_coax_stride;
  for (int i = 0; i < dt_coax_n; i++)
    for (int k = 0; k < 2; k++) {
      float v = measured[0][i * dt_coax_stride][k];
      if (v > 1.0f) v = 1.0f;
      if (v < -1.0f) v = -1.0f;
      dt_open_g[i][k] = (int16_t)(v * 32000.0f);
    }
  dt_coax_slot = s;
  return s;
}

// Impedance from a reflection, against the 50 ohm calibration load
static void dt_g2z(float gr, float gi, float *zr, float *zi) {
  float dr = 1.0f - gr, d = dr * dr + gi * gi;
  if (d < 1e-9f) d = 1e-9f;
  float nr = 1.0f + gr;                          // (1 + g) / (1 - g)
  *zr = 50.0f * (nr * dr - gi * gi) / d;
  *zi = 50.0f * (gi * dr + nr * gi) / d;
}

float dt_coaxtest_z0(dt_cable_t *c) {
  c->flags = 0;
  if (dt_coax_slot < 0) return 0;
  dt_coax_sweep(dt_coax_slot);
  dt_cable_analyze(c, frequency0, frequency1);
  if (!(c->flags & DT_CABLE_VALID) || !(c->flags & DT_CABLE_SHORT) || (c->flags & DT_CABLE_LOADED)) return -1;
  int k = 0;
  float sum = 0;
  for (int i = 0; i < dt_coax_n && i * dt_coax_stride < sweep_points; i++) {
    float or_, oi, sr, si;
    int j = i * dt_coax_stride;
    dt_g2z(dt_open_g[i][0] / 32000.0f, dt_open_g[i][1] / 32000.0f, &or_, &oi);
    dt_g2z(measured[0][j][0], measured[0][j][1], &sr, &si);
    float mo = vna_sqrtf(or_ * or_ + oi * oi), ms = vna_sqrtf(sr * sr + si * si);
    if (mo < 1e-3f || ms < 0.1f * mo || ms > 10.0f * mo) continue;
    sum += vna_sqrtf(mo * ms);
    k++;
  }
  return k >= 5 ? sum / k : 0;
}

int dt_band_cal_slot(int b) {
  if (b < 0 || b >= DT_BANDS_ALL) return -1;
#ifdef DT_CUSTOM_RANGE
  if (b == DT_BAND_CUSTOM) return dt_custom_hi > dt_custom_lo ? dt_find_cal_slot(dt_custom_lo, dt_custom_hi) : -1;
  // What dt_select_band() loads: a calibration that covers the whole view, half a band each side,
  // before one that covers the band alone. Without this the lists could name another calibration
  // than the one a band is measured with: one made for a custom range can cover a band's own edges
  // and not its view.
  { freq_t lo = dt_band_lo(b), hi = dt_band_hi(b), margin = (hi - lo) / 2;
    int slot = dt_find_cal_slot(lo - margin, hi + margin);
    if (slot >= 0) return slot; }
#endif
  return dt_find_cal_slot(dt_band_lo(b), dt_band_hi(b));
}

int dt_any_cal_slot(void) {
  for (int id = 0; id < SAVEAREA_MAX; id++) {
    const properties_t *p = get_properties(id);
    if (p && (p->_cal_status & CALSTAT_APPLY)) return id;
  }
  return -1;
}

//------------------------------------------------------------------------------
// Tune mode: one frequency, measured over and over
//------------------------------------------------------------------------------
static int8_t dt_tune_slot = -2;

void dt_tune_reset(void) { dt_tune_slot = -2; }

// Sweep only f (a short CW sweep, averaged); loads the calibration that covers it.
// Returns the slot in use, or -1 if no calibration covers f.
int dt_tune_set(freq_t f) {
  int slot = dt_find_cal_slot(f, f);
  if (slot >= 0 && slot != dt_tune_slot) load_properties(slot);
#ifdef DT_TUNE_UNCAL
  // Nothing covers f: do not keep correcting with the calibration of another range, whose
  // error terms mean nothing here and could read "No load" on any antenna (#165, #147)
  if (slot < 0) cal_status &= ~CALSTAT_APPLY;
#endif
  dt_tune_slot = slot;
  set_sweep_points(SWEEP_POINTS_MIN);
  set_sweep_frequency(ST_CW, f);
  return slot;
}

// Average of the last sweep at the tune frequency
void dt_tune_read(float *s, float *r, float *x) {
  float g[2] = {0.0f, 0.0f};
  int n = sweep_points;
  for (int i = 0; i < n; i++) { g[0] += measured[0][i][0]; g[1] += measured[0][i][1]; }
  g[0] /= n; g[1] /= n;
  *s = swr(0, g); *r = resistance(0, g); *x = reactance(0, g);
}

//------------------------------------------------------------------------------
// Import calibrations kept in the stock NanoVNA-D layout (7 slots of 16 KB,
// 401 points, just below the config page). That is where a seller's factory
// calibration, or one made in DipStick 0.6, lives. Each valid one is resampled
// to this build's points and saved to a free slot, marked as imported.
//------------------------------------------------------------------------------
#if defined(NANOVNA_F303)
#define DT_OLD_SLOTS   7
#define DT_OLD_SIZE    0x4000
#define DT_OLD_POINTS  401
#define DT_OLD_BASE    (FLASH_START_ADDRESS + FLASH_TOTAL_SIZE - SAVE_CONFIG_SIZE - DT_OLD_SLOTS * DT_OLD_SIZE)

_Static_assert(offsetof(properties_t, _cal_data) + CAL_TYPE_COUNT * DT_OLD_POINTS * 8 + 4 <= DT_OLD_SIZE, "stock record fits its slot");

uint32_t dt_old_checksum(const uint32_t *p, uint32_t len) {   // same sum as data_storage.c
  uint32_t v = 0;
  for (len /= 4; len; len--) v = ((v >> 31) | (v << 1)) + *p++;
  return v;
}

int dt_import_old_cal(void) {
  const uint32_t hdr = offsetof(properties_t, _cal_data);
  const uint32_t len = hdr + CAL_TYPE_COUNT * DT_OLD_POINTS * 2 * sizeof(float);
  int done = 0;
  // Top slot first. DipStick's slots (10 KB) lie over the stock ones (16 KB), and each one
  // overlaps only stock slots with the same or a higher number. Saving to the highest free
  // slot while reading downwards therefore only ever erases stock slots already read; reading
  // upwards erased stock slots 4 to 6 before they were read.
  for (int j = DT_OLD_SLOTS - 1; j >= 0; j--) {
    const uint8_t *src = (const uint8_t *)(DT_OLD_BASE + j * DT_OLD_SIZE);
    const properties_t *h = (const properties_t *)src;        // header fields only
    if (h->magic != PROPERTIES_MAGIC || !(h->_cal_status & CALSTAT_APPLY)) { DT_LOG("import %d: none", j); continue; }
    int n_old = h->_cal_sweep_points;
    if (n_old < 2 || n_old > DT_OLD_POINTS || h->_cal_frequency1 <= h->_cal_frequency0) continue;
    if (dt_old_checksum((const uint32_t *)src, len) != *(const uint32_t *)(src + len)) { DT_LOG("import %d: bad sum", j); continue; }
    // Already here (imported before, or the same range calibrated again)?
    bool have = false;
    for (int id = 0; id < SAVEAREA_MAX && !have; id++) {
      const properties_t *p = get_properties(id);
      have = p && p->_cal_frequency0 == h->_cal_frequency0 && p->_cal_frequency1 == h->_cal_frequency1;
    }
    if (have) { DT_LOG("import %d: have %u-%u", j, h->_cal_frequency0, h->_cal_frequency1); continue; }
    int dst = -1;                                             // a free slot, from the top
    for (int id = SAVEAREA_MAX - 1; id >= 0 && dst < 0; id--) if (!get_properties(id)) dst = id;
    if (dst < 0) break;
    memcpy(&current_props, src, hdr);
    // Not the stock firmware's settings that came with it: DipStick has no way to show or
    // clear them, and they would apply to every sweep with this calibration (and to the
    // starters saved after it). Back to what load_default_properties() sets.
    current_props._electrical_delay[0] = current_props._electrical_delay[1] = 0.0f;
    current_props._var_delay = 0.0f;
    current_props._s21_offset = 0.0f;
    current_props._portz = 50.0f;
    current_props._mode &= ~DOMAIN_MODE;                       // frequency domain, not TDR
    int n_new = n_old <= SWEEP_POINTS_MAX ? n_old : SWEEP_POINTS_MAX;
    const float *oc = (const float *)(src + hdr);              // [CAL_TYPE_COUNT][DT_OLD_POINTS][2]
    for (int k = 0; k < CAL_TYPE_COUNT; k++)
      for (int i = 0; i < n_new; i++) {
        // same frequency grid, fewer points: linear between the two nearest old points
        uint32_t num = (uint32_t)i * (n_old - 1);
        int a = num / (n_new - 1), b = a + 1 < n_old ? a + 1 : a;
        float t = (float)(num % (n_new - 1)) / (float)(n_new - 1);
        for (int c = 0; c < 2; c++)
          current_props._cal_data[k][i][c] = oc[(k * DT_OLD_POINTS + a) * 2 + c] * (1.0f - t) +
                                             oc[(k * DT_OLD_POINTS + b) * 2 + c] * t;
      }
    current_props._cal_sweep_points = n_new;
    if (current_props._sweep_points > SWEEP_POINTS_MAX) current_props._sweep_points = SWEEP_POINTS_MAX;
    for (int m = 0; m < MARKERS_MAX; m++)                     // marker positions from the longer sweep
      if (current_props._markers[m].index >= n_new) current_props._markers[m].index = n_new - 1;
    current_props._reserved = DT_CAL_IMPORTED;
    dt_cal_repair();
    caldata_save(dst);
    DT_LOG("import %d: %u-%u %dpt -> slot %d", j, h->_cal_frequency0, h->_cal_frequency1, n_old, dst);
    done++;
  }
  if (done) { int s = dt_any_cal_slot(); if (s >= 0) load_properties(s); }
  return done;
}
#endif

//------------------------------------------------------------------------------
// Calibration spike repair. Right after the signal generator changes mode
// (300 MHz on the H4) the first few readings can be taken before it settles,
// leaving a short run of nonsense error terms. Any point more than 0.1 away
// from the median of its 7 neighbours is replaced by a straight line between
// the nearest good points. Real steps between modes are far smaller than that.
// Returns the number of points repaired.
//------------------------------------------------------------------------------
static float dt_med7(float *v, int n) {
  for (int i = 1; i < n; i++)
    for (int j = i; j > 0 && v[j] < v[j - 1]; j--) { float t = v[j]; v[j] = v[j - 1]; v[j - 1] = t; }
  return v[n / 2];
}

#ifdef DT_V2
// The V2 stores raw OPEN/SHORT/LOAD readings, not error terms, and has no
// 300 MHz generator mode change: nothing to repair.
int dt_cal_repair(void) { return 0; }
#else
int dt_cal_repair(void) {
  // One bit per point (from Specter242's pull request #37): 176 bytes of RAM back on the H4
  static uint8_t bad[(SWEEP_POINTS_MAX + 7) / 8];
  #define DT_BAD_GET(idx)    ((bad[(idx) >> 3] >> ((idx) & 7)) & 1)
  #define DT_BAD_SET(idx, v) do { if (v) bad[(idx) >> 3] |= (uint8_t)(1u << ((idx) & 7)); else bad[(idx) >> 3] &= (uint8_t)~(1u << ((idx) & 7)); } while (0)
  int n = cal_sweep_points, fixed = 0;
  if (n > SWEEP_POINTS_MAX) n = SWEEP_POINTS_MAX;
#ifdef DT_S21
  // ...and the transmission term, when the calibration has the THRU step. It is 1 / (the THRU
  // reading), of any size, so it is judged against its own size: more than 30% off the median.
  for (int k = 0; k < ((cal_status & CALSTAT_ET) ? 4 : 3); k++) {
#else
  for (int k = 0; k < 3; k++) {                      // directivity, source match, tracking
#endif
    float (*x)[2] = current_props._cal_data[k];
    for (int i = 0; i < n; i++) {
      float re[7], im[7];
      int lo = i - 3 < 0 ? 0 : i - 3, hi = i + 4 > n ? n : i + 4, m = 0;
      for (int j = lo; j < hi; j++, m++) { re[m] = x[j][0]; im[m] = x[j][1]; }
#ifdef DT_S21
      float mr = dt_med7(re, m), mi = dt_med7(im, m), dr = x[i][0] - mr, di = x[i][1] - mi;
      DT_BAD_SET(i, dr * dr + di * di > (k < 3 ? 0.01f : 0.09f * (mr * mr + mi * mi)));
#else
      float dr = x[i][0] - dt_med7(re, m), di = x[i][1] - dt_med7(im, m);
      DT_BAD_SET(i, dr * dr + di * di > 0.01f);
#endif
    }
    for (int i = 0; i < n; i++) {
      if (!DT_BAD_GET(i)) continue;
      int a = i - 1, b = i + 1;
      while (a >= 0 && DT_BAD_GET(a)) a--;
      while (b < n && DT_BAD_GET(b)) b++;
      for (int c = 0; c < 2; c++) {
        float v;
        if (a < 0 && b >= n) v = x[i][c];
        else if (a < 0) v = x[b][c];
        else if (b >= n) v = x[a][c];
        else { float t = (float)(i - a) / (float)(b - a); v = x[a][c] * (1.0f - t) + x[b][c] * t; }
        x[i][c] = v;
      }
      fixed++;
    }
  }
  #undef DT_BAD_GET
  #undef DT_BAD_SET
  if (fixed) DT_LOG("cal repair: %d points", fixed);
  return fixed;
}
#endif // !DT_V2

// Returns saved slot that was loaded, or -1 if none matched
int dt_select_band(int b) {
  if (b < 0 || b >= DT_BANDS_ALL) return -1;
  freq_t lo = dt_band_lo(b), hi = dt_band_hi(b);
  freq_t margin = (hi - lo) / 2;                     // show half a band each side
#ifdef DT_CUSTOM_RANGE
  if (b == DT_BAND_CUSTOM) {
    if (hi <= lo) return -1;                         // none set
    margin = 0;                                      // what was typed is what is swept
  }
#endif
  freq_t start = lo - margin, stop = hi + margin;
  // Prefer a slot covering the whole view, then one covering at least the band
  int slot = dt_find_cal_slot(start, stop);
  if (slot < 0) slot = dt_find_cal_slot(lo, hi);
  DT_LOG("band %d slot %d", b, slot);
  if (slot >= 0) load_properties(slot);
  else cal_status &= ~CALSTAT_APPLY;                 // a calibration for another range would be wrong here: show NO CAL
  set_sweep_frequency(ST_START, start);
  set_sweep_frequency(ST_STOP,  stop);
  dt_band = b;
  dt_mode_apply();                               // keep the chosen mode; snap TARGET to its segment
  dt_enter();
  return slot;
}

#endif // __DT_ANALYZER__
