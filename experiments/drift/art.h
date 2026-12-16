#pragma once
#include <cstring>
#include <cstdio>
#include <FL/fl_utf8.h>
#include <algorithm>
#include <cmath>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>
#define STBI_MAX_DIMENSIONS 10000
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#define STBI_ONLY_BMP
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

using namespace std;
struct Color {
  unsigned char r, g, b;
};
struct Frame {
  int w, h;
  vector<Color> pixels;
  Frame(int width, int height) : w(width), h(height) {
    if (w < 1 || h < 1 || w > 10000 || h > 10000 || w * h > 25000000)
      throw runtime_error("Image exceeds the 25 MP limit.");
    pixels.resize(w * h);
  }
  Color &at(int x, int y) { return pixels[y * w + x]; }
};
Color mix(Color a, Color b, float t) {
  t = clamp(t, 0.f, 1.f);
  return {(unsigned char)(a.r + (b.r - a.r) * t),
          (unsigned char)(a.g + (b.g - a.g) * t),
          (unsigned char)(a.b + (b.b - a.b) * t)};
}
float noise(unsigned i) {
  i ^= i >> 16;
  i *= 0x7feb352du;
  i ^= i >> 15;
  i *= 0x846ca68bu;
  i ^= i >> 16;
  return (i & 65535) / 65535.f;
}
float ridge(float x, int seed) {
  float y = 0;
  for (int f = 4; f <= 1024; f *= 2) {
    float k = x * f + seed;
    unsigned j = k;
    y += (noise(j) * (1 - (k - j)) + noise(j + 1) * (k - j) - .5f) *
         powf(4.f / f, .76f);
  }
  return y;
}
Frame landscape(int id, int w, int h) {
  struct Theme {
    Color top, glow, sun, nearColor;
    float sx, sy;
  };
  static const Theme themes[] = {
      {{42, 36, 98},
       {255, 141, 103},
       {255, 234, 159},
       {16, 19, 50},
       .64f,
       .38f},
      {{5, 22, 53}, {49, 218, 193}, {229, 255, 239}, {6, 23, 42}, .35f, .31f},
      {{67, 99, 170},
       {250, 196, 218},
       {255, 250, 241},
       {34, 38, 88},
       .54f,
       .33f}};
  auto t = themes[id];
  Frame out(w, h);
  int shore = int(h * .72);
  for (int x = 0; x < w; x++) {
    float u = float(x) / w, dx = (u - t.sx) * w / h;
    float line[5];
    for (int i = 0; i < 5; i++) {
      line[i] = .47f + .054f * i + ridge(u, 100 * id + 21 * i + 10) * .14f -
                .21f * abs(u - t.sx);
      if (i == 4)
        line[i] -= noise(unsigned(u * 500)) * .022f;
    }
    for (int y = 0; y < shore; y++) {
      float v = float(y) / h, dy = v - t.sy, d = sqrtf(dx * dx + dy * dy);
      Color c = mix(t.top, t.glow, v * 1.58f);
      c = mix(c, t.sun, .27f * expf(-d * 5));
      if (v < .36f && noise(x + y * w) > .9994f)
        c = mix(c, t.sun, .65f);
      if (d < .109f)
        c = t.sun;
      for (int i = 0; i < 5; i++)
        if (v > line[i])
          c = mix(t.glow, t.nearColor, .28f + .18f * i);
      out.at(x, y) = c;
    }
  }
  for (int y = shore; y < h; y++) {
    float r = float(y - shore) / (h - shore);
    float wave = noise(y) * .65f + .35f * sinf(y * 2.8f);
    for (int x = 0; x < w; x++) {
      float u = float(x) / w;
      int sample = clamp(int(shore - 1 - r * h * .49f + wave * h * .035f), 0,
                         max(0, shore - 1));
      Color c = mix(out.at(x, sample), t.top, .28f + .38f * r);
      if (abs(u - t.sx + .035f * (wave - .25f)) < .075f * noise(y + 11) &&
          wave > .31f)
        c = mix(c, t.sun, .72f * (1 - r));
      out.at(x, y) = mix(c, t.glow, .12f * wave);
    }
  }
  return out;
}
Frame photo(const string &path) {
  unique_ptr<FILE, decltype(&fclose)> f(fl_fopen(path.c_str(), "rb"), fclose);
  if (!f)
    throw runtime_error("Photo missing or unreadable.");
  if (fseek(f.get(), 0, SEEK_END) || ftell(f.get()) < 1 ||
      ftell(f.get()) > 50000000)
    throw runtime_error("Use a photo under 50 MB.");
  rewind(f.get());
  int w, h, n;
  if (!stbi_info_from_file(f.get(), &w, &h, &n))
    throw runtime_error("Choose a valid JPEG, PNG or BMP.");
  Frame src(w, h);
  rewind(f.get());
  unique_ptr<unsigned char, decltype(&stbi_image_free)> p(
      stbi_load_from_file(f.get(), &w, &h, &n, 3), stbi_image_free);
  if (!p || w != src.w || h != src.h)
    throw runtime_error("Could not decode photo.");
  memcpy(src.pixels.data(), p.get(), 3 * w * h);
  return src;
}
Frame scalePhoto(const Frame &src, int w, int h, bool fit) {
  Frame out(w, h);
  double a = double(src.w) / w, b = double(src.h) / h,
         s = fit ? max(a, b) : min(a, b);
  for (int y = 0; y < h; y++)
    for (int x = 0; x < w; x++) {
      int sx = floor((x + .5 - w * .5) * s + src.w * .5),
          sy = floor((y + .5 - h * .5) * s + src.h * .5);
      if (sx >= 0 && sx < src.w && sy >= 0 && sy < src.h)
        out.at(x, y) = src.pixels[sy * src.w + sx];
    }
  return out;
}
