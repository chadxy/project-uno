#define TESTING
#include "main.cpp"
#include <cassert>
#include <iostream>
int main() {
  auto temp =
      fs::temp_directory_path() /
      ("drift-test-" + to_string(Clock::now().time_since_epoch().count()));
  assert(fs::create_directory(temp));
  auto good = (temp / "test image.bmp").u8string(),
       bad = (temp / "bad.jpg").u8string();
  ofstream(bad) << "invalid photo";
  for (int i = 0; i < 3; i++) {
    auto f = landscape(i, 193, 101);
    bitmap(f, fs::u8path(good));
    auto copy = photo(good);
    assert(copy.w == 193 && copy.h == 101);
    assert(!memcmp(copy.pixels.data(), f.pixels.data(), 193 * 101 * 3));
    assert(scalePhoto(copy, 101, 193, true).at(1, 1).r == 0);
    assert(scalePhoto(copy, 101, 193, false).at(1, 1).r > 0);
  }
  bool rejected = false;
  try {
    Frame huge(9999, 9999);
  } catch (runtime_error &) {
    rejected = true;
  }
  assert(rejected);
  App app;
  app.win.show();
  Fl::check();
  assert(!app.fit->visible());
  app.advanced->do_callback();
  assert(app.fit->visible());
  // The old shuffle could hit a corrupt entry, wrap back to the
  // current photo, and stop before checking the other readable one.
  app.loadList({good, good, bad});
  app.randomize = true;
  app.rng.seed(1);
  app.advance();
  assert(app.index == 4);
  app.randomize = false;
  app.loadList({bad, good, bad});
  assert(app.index == 4 && app.files.size() == 3);
  auto saved = app.source;
  app.protect([&] { app.loadList({bad, bad}); });
  assert(app.index == 4 && app.source == saved && app.files.at(1) == good);
  app.loadList({good, bad, good});
  assert(app.index == 3);
  app.advance();
  assert(app.index == 5);
  app.protect([&] { app.loadList({bad}); });
  assert(app.files.size() == 3 && app.index == 5);
  fs::remove(good);
  app.interval->do_callback();
  app.due = Clock::now();
  app.tick();
  assert(app.index == 5 && app.intervalId == 0);
  app.tiles[0]->do_callback();
  assert(app.files.empty());
  for (int i = 0; i < 12; i++) {
    app.effect->do_callback();
    app.dim->do_callback();
    app.speed->do_callback();
    app.next->do_callback();
    app.fit->do_callback();
    app.tick();
    Fl::check();
  }
  assert(app.brightness == 70 && app.rate == 1 && app.fx == 1);
  app.interval->do_callback();
  app.due = Clock::now();
  app.tick();
  assert(app.index == 1);
  app.simple->do_callback();
  assert(!app.fit->visible());
#ifndef _WIN32
  assert(uri("/a b#") == "file:///a%20b%23");
  assert(run({"true"}) && !run({"false"}));
  if (getenv("DRIFT_TEST_DISPLAY")) {
    // Simulate both desktop outcomes without touching real wallpaper settings.
    app.start();
    auto layer = app.live.get();
    app.apply([](const Frame &) { throw runtime_error("Snapshot failed"); });
    assert(!app.still->active() && !app.liveButton->active());
    app.job.wait();
    app.tick();
    assert(app.live.get() == layer && app.background);
    assert(string(app.status->label()) == "Snapshot failed");
    assert(app.still->active() && app.liveButton->active());

    app.apply([](const Frame &) {});
    assert(app.live.get() == layer);
    app.job.wait();
    app.tick();
    assert(!app.live && !app.background);
    assert(app.still->active() && app.liveButton->active());

    for (int i = 0; i < 3; i++) {
      app.start();
      Fl::check();
      assert(app.live && app.background);
      app.advance();
      app.tick();
      Fl::check();
      app.stop();
      assert(!app.live);
    }
  }
#endif
  app.win.do_callback();
  fs::remove(bad);
  fs::remove(temp);
  cout << "Drift checks passed" << endl;
}
